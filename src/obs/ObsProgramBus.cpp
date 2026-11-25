#include "ObsProgramBus.h"

#include <algorithm>
#include <cmath>

namespace fourclip {

ObsProgramBus::ObsProgramBus(const ObsSourceFactory &factory, const VideoFormat &format, ObsTransitionSet &transitions)
    : m_transitions(transitions)
    , m_black(factory.solidColor(QStringLiteral("4clip · preto"), Qt::black, format))
{
    activate(m_transitions.fade());
}

ObsProgramBus::~ObsProgramBus()
{
    for (uint32_t channel = ProgramChannel; channel <= StingerTrackChannel; ++channel)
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

bool ObsProgramBus::startAuto(const TransitionSpec &spec, obs_source_t *destination)
{
    const ObsTransitionSet::Automatic transition = m_transitions.automatic(spec);
    activate(transition.source);
    m_manualRunning = false;
    // Stinger: a libobs usa a duração do vídeo (duração fixa) e ignora a pedida.
    const bool started = obs_transition_start(m_active, OBS_TRANSITION_MODE_AUTO,
                                              static_cast<uint32_t>(transition.durationMs), destination);
    if (started && spec.kind == TransitionKind::Stinger)
        playTrack(transition.stinger);
    return started;
}

void ObsProgramBus::setManual(const TransitionSpec &spec, double position, obs_source_t *destination)
{
    if (!m_manualRunning) {
        m_manualTarget = nullptr;
        activate(m_transitions.manual(spec));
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

// A trilha entra no canal dela (só som, Master) e toca do começo; sem trilha, a anterior sai.
void ObsProgramBus::playTrack(const ObsStinger *stinger)
{
    obs_source_t *track = stinger ? stinger->track() : nullptr;
    OBSSourceAutoRelease current = obs_get_output_source(StingerTrackChannel);
    if (track && current.Get() == track) {
        stinger->restartTrack();
        return;
    }
    obs_set_output_source(StingerTrackChannel, track);
}

} // namespace fourclip
