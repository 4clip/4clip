#include "ObsTransitionSet.h"

#include "Logging.h"
#include "ObsMergeTransition.h"

#include <QFileInfo>

#include <utility>

namespace take {

namespace {

struct FixedType
{
    TransitionKind kind;
    const char *type;
};

constexpr FixedType FixedTypes[] = {
    {TransitionKind::Cut, "cut_transition"},
    {TransitionKind::Fade, "fade_transition"},
    {TransitionKind::Merge, ObsMergeTransition::Id},
    {TransitionKind::Wipe, "wipe_transition"},
};

// Luma wipe: a imagem nova aparece primeiro onde a luma é escura. linear-h vai do preto (à
// esquerda) ao branco e linear-v do preto (em cima) ao branco; luma_invert inverte o sentido.
struct WipeLuma
{
    WipeDirection direction;
    const char *image;
    bool invert;
};

constexpr WipeLuma WipeLumas[] = {
    {WipeDirection::Left, "linear-h.png", false},
    {WipeDirection::Right, "linear-h.png", true},
    {WipeDirection::Up, "linear-v.png", false},
    {WipeDirection::Down, "linear-v.png", true},
};

} // namespace

ObsTransitionSet::ObsTransitionSet(StopCallback onStop)
    : m_onStop(std::move(onStop))
{
    ObsMergeTransition::registerType();
    for (const FixedType &fixed : FixedTypes) {
        if (obs_source_t *transition = create(fixed.type))
            m_fixed.emplace(fixed.kind, OBSSourceAutoRelease(transition));
    }
}

ObsTransitionSet::~ObsTransitionSet()
{
    for (auto &[kind, transition] : m_fixed)
        forget(transition);
    for (auto &[path, stinger] : m_stingers)
        forget(stinger->source());
}

ObsStinger::State ObsTransitionSet::prepare(const TransitionSpec &spec)
{
    if (spec.kind != TransitionKind::Stinger)
        return ObsStinger::State::Ready;
    const QString &path = spec.stinger.videoPath;
    if (path.isEmpty() || !QFileInfo::exists(path))
        return ObsStinger::State::Failed;
    const ObsStinger::State state = stinger(path).prepare(spec.stinger);
    if (state == ObsStinger::State::Failed)
        dropStinger(path); // tenta abrir de novo na próxima vez (o arquivo pode ter sido trocado)
    return state;
}

ObsTransitionSet::Automatic ObsTransitionSet::automatic(const TransitionSpec &spec)
{
    if (spec.kind == TransitionKind::Stinger) {
        const auto found = m_stingers.find(spec.stinger.videoPath);
        if (found != m_stingers.end() && found->second->source())
            return {found->second->source(), found->second->videoDurationMs(), found->second->track()};
        return {fade(), spec.durationMs, nullptr};
    }
    if (spec.kind == TransitionKind::Wipe)
        configureWipe(spec.wipeDirection);
    return {fixed(spec.kind), spec.durationMs, nullptr};
}

obs_source_t *ObsTransitionSet::manual(const TransitionSpec &spec)
{
    if (spec.kind == TransitionKind::Stinger)
        return fade();
    if (spec.kind == TransitionKind::Wipe)
        configureWipe(spec.wipeDirection);
    return fixed(spec.kind);
}

obs_source_t *ObsTransitionSet::fade() const
{
    return fixed(TransitionKind::Fade);
}

void ObsTransitionSet::onTransitionStop(void *data, calldata_t *)
{
    auto *set = static_cast<ObsTransitionSet *>(data);
    if (set->m_onStop)
        set->m_onStop();
}

obs_source_t *ObsTransitionSet::create(const char *type)
{
    obs_source_t *transition = obs_source_create_private(type, "Take · transição", nullptr);
    if (transition && !obs_obj_get_data(transition)) {
        obs_source_release(transition); // tipo registrado, mas não iniciou (ex.: efeito do Merge)
        transition = nullptr;
    }
    if (!transition) {
        qCWarning(lcEngine) << "Transição indisponível na libobs:" << type;
        return nullptr;
    }
    listen(transition);
    return transition;
}

void ObsTransitionSet::listen(obs_source_t *transition)
{
    signal_handler_connect(obs_source_get_signal_handler(transition), "transition_stop", onTransitionStop, this);
}

void ObsTransitionSet::forget(obs_source_t *transition)
{
    if (transition)
        signal_handler_disconnect(obs_source_get_signal_handler(transition), "transition_stop", onTransitionStop,
                                  this);
}

obs_source_t *ObsTransitionSet::fixed(TransitionKind kind) const
{
    const auto found = m_fixed.find(kind);
    if (found != m_fixed.end())
        return found->second;
    const auto fallback = m_fixed.find(TransitionKind::Fade);
    return fallback != m_fixed.end() ? fallback->second.Get() : nullptr;
}

// Só quando a direção muda: cada update do luma wipe relê a imagem do disco.
void ObsTransitionSet::configureWipe(WipeDirection direction)
{
    const auto found = m_fixed.find(TransitionKind::Wipe);
    if (found == m_fixed.end() || m_wipeDirection == direction)
        return;
    for (const WipeLuma &luma : WipeLumas) {
        if (luma.direction != direction)
            continue;
        OBSDataAutoRelease settings = obs_data_create();
        obs_data_set_string(settings, "luma_image", luma.image);
        obs_data_set_bool(settings, "luma_invert", luma.invert);
        obs_source_update(found->second, settings);
        m_wipeDirection = direction;
    }
}

ObsStinger &ObsTransitionSet::stinger(const QString &videoPath)
{
    const auto found = m_stingers.find(videoPath);
    if (found != m_stingers.end())
        return *found->second;
    evictIdleStinger();
    auto created = std::make_unique<ObsStinger>(videoPath);
    if (created->source())
        listen(created->source());
    return *m_stingers.emplace(videoPath, std::move(created)).first->second;
}

void ObsTransitionSet::dropStinger(const QString &videoPath)
{
    const auto found = m_stingers.find(videoPath);
    if (found == m_stingers.end())
        return;
    obs_source_t *source = found->second->source();
    if (source && obs_source_active(source))
        return;
    forget(source);
    m_stingers.erase(found);
}

// Sem limite, cada vídeo de stinger usado ficaria aberto. Sai um que não está no ar.
void ObsTransitionSet::evictIdleStinger()
{
    if (static_cast<int>(m_stingers.size()) < MaxStingers)
        return;
    for (const auto &[path, stinger] : m_stingers) {
        if (!stinger->source() || !obs_source_active(stinger->source())) {
            const QString idle = path; // dropStinger apaga o item de onde `path` vem
            dropStinger(idle);
            return;
        }
    }
}

} // namespace take
