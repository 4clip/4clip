#pragma once

#include "Engine.h"
#include "ObsSourceFactory.h"
#include "Project.h"

#include <obs.hpp>

#include <functional>
#include <map>

namespace take {

// Saída final da libobs, por canais:
//   canal 0      transição ativa (program e transições)
//   canais 1–4   overlays 1–4
//   canal 5      preto do FTB (fica por cima de tudo)
class ObsProgramBus
{
public:
    // Chamado quando uma transição termina. Atenção: vem de uma thread da libobs.
    using FinishedCallback = std::function<void()>;

    ObsProgramBus(const ObsSourceFactory &factory, const VideoFormat &format, FinishedCallback onFinished);
    ~ObsProgramBus();
    ObsProgramBus(const ObsProgramBus &) = delete;
    ObsProgramBus &operator=(const ObsProgramBus &) = delete;

    void setProgram(obs_source_t *scene);
    bool startAuto(TransitionKind kind, int durationMs, obs_source_t *destination);
    void setManual(TransitionKind kind, double position, obs_source_t *destination);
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

    static void onTransitionStop(void *data, calldata_t *params);

    void createTransitions();
    obs_source_t *transitionFor(TransitionKind kind) const;
    void activate(obs_source_t *transition);

    std::map<TransitionKind, OBSSourceAutoRelease> m_transitions;
    obs_source_t *m_active = nullptr; // um dos m_transitions
    bool m_manualRunning = false;
    // Cena para onde uma transição manual foi completada (posição 1): a libobs termina a mistura
    // sozinha (suavizada); o setProgram dessa mesma cena não pode cortar no meio dela.
    obs_source_t *m_manualTarget = nullptr;
    OBSSourceAutoRelease m_black;
    FinishedCallback m_onFinished;
};

} // namespace take
