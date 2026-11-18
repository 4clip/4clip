#include "ObsProgramBus.h"

#include "Logging.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace take {

namespace {

// Tipos de transição da libobs para cada transição do Take. Merge e Stinger ainda
// não têm equivalente próprio (stinger precisa de um vídeo) e usam fade por enquanto.
const char *obsTransitionType(TransitionKind kind)
{
    switch (kind) {
    case TransitionKind::Cut: return "cut_transition";
    case TransitionKind::Wipe: return "wipe_transition";
    case TransitionKind::Fade:
    case TransitionKind::Merge:
    case TransitionKind::Stinger: return "fade_transition";
    }
    return "fade_transition";
}

} // namespace

ObsProgramBus::ObsProgramBus(const ObsSourceFactory &factory, const VideoFormat &format, FinishedCallback onFinished)
    : m_black(factory.solidColor(QStringLiteral("Take · preto"), Qt::black, format))
    , m_onFinished(std::move(onFinished))
{
    createTransitions();
    activate(transitionFor(TransitionKind::Fade));
}

ObsProgramBus::~ObsProgramBus()
{
    for (auto &[kind, transition] : m_transitions)
        signal_handler_disconnect(obs_source_get_signal_handler(transition), "transition_stop", onTransitionStop, this);
    for (uint32_t channel = ProgramChannel; channel <= FadeToBlackChannel; ++channel)
        obs_set_output_source(channel, nullptr);
}

void ObsProgramBus::setProgram(obs_source_t *scene)
{
    m_manualRunning = false;
    if (scene && scene == m_manualTarget) {
        m_manualTarget = nullptr;
        return; // a transição manual já está terminando nessa cena
    }
    m_manualTarget = nullptr;
    obs_transition_set(m_active, scene);
}

namespace {
constexpr float ManualTorque = 8.0f; // os valores do OBS Studio para a T-bar
constexpr float ManualClamp = 0.05f;
} // namespace

bool ObsProgramBus::startAuto(TransitionKind kind, int durationMs, obs_source_t *destination)
{
    activate(transitionFor(kind));
    m_manualRunning = false;
    return obs_transition_start(m_active, OBS_TRANSITION_MODE_AUTO, static_cast<uint32_t>(durationMs), destination);
}

void ObsProgramBus::setManual(TransitionKind kind, double position, obs_source_t *destination)
{
    if (!m_manualRunning) {
        m_manualTarget = nullptr;
        activate(transitionFor(kind));
        obs_transition_start(m_active, OBS_TRANSITION_MODE_MANUAL, 0, destination);
        // Suaviza saltos do mouse: a imagem persegue a posição da barra em vez de pular.
        obs_transition_set_manual_torque(m_active, ManualTorque, ManualClamp);
        m_manualRunning = true;
    }
    obs_transition_set_manual_time(m_active, static_cast<float>(position));
    // Na libobs, tempo 1 termina a transição na cena nova e tempo 0 a encerra na antiga
    // (obs_transition_set). Nos dois casos a próxima posição > 0 precisa começar outra.
    if (position >= 1.0) {
        m_manualRunning = false;
        m_manualTarget = destination;
    } else if (position <= 0.0) {
        m_manualRunning = false;
    }
}

double ObsProgramBus::position() const
{
    return static_cast<double>(obs_transition_get_time(m_active));
}

void ObsProgramBus::setOverlay(int slot, obs_source_t *scene)
{
    if (slot < 0 || slot >= OverlayChannelCount)
        return;
    obs_set_output_source(FirstOverlayChannel + static_cast<uint32_t>(slot), scene);
}

void ObsProgramBus::setBlackLevel(double level)
{
    if (level <= 0.0) {
        obs_set_output_source(FadeToBlackChannel, nullptr);
        return;
    }
    const int alpha = static_cast<int>(std::lround(std::min(level, 1.0) * 255.0));
    ObsSourceFactory::recolor(m_black, QColor(0, 0, 0, alpha));
    obs_set_output_source(FadeToBlackChannel, m_black);
}

void ObsProgramBus::setFormat(const VideoFormat &format)
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_int(settings, "width", format.width);
    obs_data_set_int(settings, "height", format.height);
    obs_source_update(m_black, settings); // junta com o que já há: a cor (e o alfa) ficam
}

void ObsProgramBus::onTransitionStop(void *data, calldata_t *)
{
    auto *bus = static_cast<ObsProgramBus *>(data);
    if (bus->m_onFinished)
        bus->m_onFinished();
}

void ObsProgramBus::createTransitions()
{
    for (TransitionKind kind : {TransitionKind::Cut, TransitionKind::Fade, TransitionKind::Wipe}) {
        OBSSourceAutoRelease transition = obs_source_create_private(obsTransitionType(kind), "Take · transição", nullptr);
        if (!transition) {
            qCWarning(lcEngine) << "Transição indisponível na libobs:" << obsTransitionType(kind);
            continue;
        }
        signal_handler_connect(obs_source_get_signal_handler(transition), "transition_stop", onTransitionStop, this);
        m_transitions.emplace(kind, std::move(transition));
    }
}

obs_source_t *ObsProgramBus::transitionFor(TransitionKind kind) const
{
    const char *type = obsTransitionType(kind);
    for (const auto &[candidate, transition] : m_transitions) {
        if (qstrcmp(obsTransitionType(candidate), type) == 0)
            return transition;
    }
    return m_transitions.empty() ? nullptr : m_transitions.begin()->second.Get();
}

void ObsProgramBus::activate(obs_source_t *transition)
{
    if (!transition || transition == m_active)
        return;

    // A nova transição começa mostrando o que já está no ar.
    if (m_active) {
        OBSSourceAutoRelease current = obs_transition_get_active_source(m_active);
        obs_transition_set(transition, current);
    }
    m_active = transition;
    obs_set_output_source(ProgramChannel, transition);
}

} // namespace take
