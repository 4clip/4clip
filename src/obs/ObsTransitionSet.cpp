#include "ObsTransitionSet.h"

#include "Logging.h"
#include "ObsMergeTransition.h"

#include <utility>

namespace fourclip {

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
    , m_stingers([this](obs_source_t *source) { listen(source); }, [this](obs_source_t *source) { forget(source); })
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
}

ObsStinger::State ObsTransitionSet::prepare(const TransitionSpec &spec)
{
    if (spec.kind != TransitionKind::Stinger) {
        m_stingers.clearInUse();
        return ObsStinger::State::Ready;
    }
    return m_stingers.prepare(spec.stinger);
}

ObsTransitionSet::Automatic ObsTransitionSet::automatic(const TransitionSpec &spec)
{
    if (spec.kind == TransitionKind::Stinger) {
        const auto [stinger, durationMs] = m_stingers.ready(spec.stinger);
        if (stinger)
            return {stinger->source(), durationMs, stinger};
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
    obs_source_t *transition = obs_source_create_private(type, "4clip · transição", settings);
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

} // namespace fourclip
