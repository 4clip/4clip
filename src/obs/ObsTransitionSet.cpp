#include "ObsTransitionSet.h"

#include "Logging.h"
#include "ObsMergeTransition.h"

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
        if (obs_source_t *transition = create(fixed.type, nullptr))
            m_fixed.emplace(fixed.kind, OBSSourceAutoRelease(transition));
    }
    createWipes();
}

ObsTransitionSet::~ObsTransitionSet()
{
    for (auto &[kind, transition] : m_fixed)
        forget(transition);
    for (auto &[direction, transition] : m_wipes)
        forget(transition);
    for (auto &[key, stinger] : m_stingers)
        forget(stinger->source());
}

// Arquivo que não abre fica marcado (ObsVideoDurations) até mudar no disco: o próximo aperto cai
// para Fade na hora, sem esperar o vídeo de novo.
ObsStinger::State ObsTransitionSet::prepare(const TransitionSpec &spec)
{
    if (spec.kind != TransitionKind::Stinger)
        return ObsStinger::State::Ready;
    const QString &path = spec.stinger.videoPath;
    const ObsVideoDurations::Probe video = m_durations.probe(path);
    if (video.state != ObsStinger::State::Ready)
        return video.state;
    const StingerKey key{path, ObsStinger::cutPointMs(spec.stinger, video.durationMs)};
    const ObsStinger::State state = stinger(key).prepare(spec.stinger.audioPath);
    if (state == ObsStinger::State::Failed) {
        m_durations.markFailed(path);
        dropStinger(key);
    }
    return state;
}

ObsTransitionSet::Automatic ObsTransitionSet::automatic(const TransitionSpec &spec)
{
    if (spec.kind == TransitionKind::Stinger) {
        const ObsVideoDurations::Probe video = m_durations.probe(spec.stinger.videoPath);
        const StingerKey key{spec.stinger.videoPath, ObsStinger::cutPointMs(spec.stinger, video.durationMs)};
        const auto found = video.state == ObsStinger::State::Ready ? m_stingers.find(key) : m_stingers.end();
        if (found != m_stingers.end() && found->second->source())
            return {found->second->source(), video.durationMs, found->second.get()};
        return {fade(), spec.durationMs, nullptr};
    }
    if (spec.kind == TransitionKind::Wipe)
        return {wipe(spec.wipeDirection), spec.durationMs, nullptr};
    return {fixed(spec.kind), spec.durationMs, nullptr};
}

obs_source_t *ObsTransitionSet::manual(const TransitionSpec &spec)
{
    if (spec.kind == TransitionKind::Stinger)
        return fade();
    if (spec.kind == TransitionKind::Wipe)
        return wipe(spec.wipeDirection);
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

obs_source_t *ObsTransitionSet::create(const char *type, obs_data_t *settings)
{
    obs_source_t *transition = obs_source_create_private(type, "Take · transição", settings);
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

void ObsTransitionSet::createWipes()
{
    for (const WipeLuma &luma : WipeLumas) {
        OBSDataAutoRelease settings = obs_data_create();
        obs_data_set_string(settings, "luma_image", luma.image);
        obs_data_set_bool(settings, "luma_invert", luma.invert);
        if (obs_source_t *transition = create("wipe_transition", settings))
            m_wipes.emplace(luma.direction, OBSSourceAutoRelease(transition));
    }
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

obs_source_t *ObsTransitionSet::wipe(WipeDirection direction) const
{
    const auto found = m_wipes.find(direction);
    return found != m_wipes.end() ? found->second.Get() : fade();
}

ObsStinger &ObsTransitionSet::stinger(const StingerKey &key)
{
    const auto found = m_stingers.find(key);
    if (found != m_stingers.end())
        return *found->second;
    evictIdleStinger();
    auto created = std::make_unique<ObsStinger>(key.first, key.second);
    if (created->source())
        listen(created->source());
    return *m_stingers.emplace(key, std::move(created)).first->second;
}

void ObsTransitionSet::dropStinger(const StingerKey &key)
{
    const auto found = m_stingers.find(key);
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
    for (const auto &[key, stinger] : m_stingers) {
        if (!stinger->source() || !obs_source_active(stinger->source())) {
            const StingerKey idle = key; // dropStinger apaga o item de onde `key` vem
            dropStinger(idle);
            return;
        }
    }
}

} // namespace take
