#pragma once

#include "Engine.h"
#include "ObsSourceFactory.h"
#include "ObsTransitionSet.h"
#include "Project.h"

#include <obs.hpp>

namespace fourclip {

// Saída final da libobs, por canais:
//   canal 0      transição ativa (program e transições)
//   canais 1–3   overlays 1–3 (OverlayChannelCount)
//   canal 4      preto do FTB (fica por cima de tudo)
//   canal 5      trilha do stinger (cena com o item em escala 0: só som; ObsStinger)
// As transições vêm de ObsTransitionSet (o fim delas também é avisado por ele).
class ObsProgramBus
{
public:
    ObsProgramBus(const ObsSourceFactory &factory, const VideoFormat &format, ObsTransitionSet &transitions);
    ~ObsProgramBus();
    ObsProgramBus(const ObsProgramBus &) = delete;
    ObsProgramBus &operator=(const ObsProgramBus &) = delete;

    void setProgram(obs_source_t *scene);
    // Stinger: só depois de ObsTransitionSet::prepare() == Ready (senão roda Fade).
    bool startAuto(const TransitionSpec &spec, obs_source_t *destination);
    void setManual(const TransitionSpec &spec, double position, obs_source_t *destination);
    double position() const;

    void setOverlay(int slot, obs_source_t *scene);
    // 0 = sem preto, 1 = tela toda preta. Valores intermediários fazem o fade do FTB.
    void setBlackLevel(double level);
    // Formato novo do vídeo: o preto do FTB precisa cobrir o canvas inteiro (a libobs não o
    // estica). O nível atual do FTB continua.
    void setFormat(const VideoFormat &format);

private:
    static constexpr uint32_t ProgramChannel = 0;
    static constexpr uint32_t FirstOverlayChannel = 1;
    static constexpr uint32_t FadeToBlackChannel = FirstOverlayChannel + OverlayChannelCount;
    static constexpr uint32_t StingerTrackChannel = FadeToBlackChannel + 1;

    void activate(obs_source_t *transition);
    void playTrack(const ObsStinger *stinger);

    ObsTransitionSet &m_transitions;
    obs_source_t *m_active = nullptr; // uma das fontes de m_transitions
    bool m_manualRunning = false;
    // Cena para onde uma transição manual foi completada (posição 1): a libobs termina a mistura
    // sozinha (suavizada); o setProgram dessa mesma cena não pode cortar no meio dela.
    obs_source_t *m_manualTarget = nullptr;
    OBSSourceAutoRelease m_black;
};

} // namespace fourclip
