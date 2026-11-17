#pragma once

#include "Input.h"
#include "Project.h"

#include <QObject>
#include <QString>

namespace take {

enum class TransitionKind {
    Cut,
    Fade,
    Merge,
    Wipe,
    Stinger,
};

// Interface do motor de vídeo e áudio.
//
// Os controladores decidem o estado do switcher; o motor só executa os comandos
// e informa progresso, estatísticas e níveis. Nenhuma regra de negócio mora aqui,
// para que trocar o motor (simulado -> libobs) não mude o comportamento do app.
//
// Implementações: SimulatedEngine (hoje) e ObsEngine (libobs, etapa 2).
class Engine : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;
    ~Engine() override = default;

    virtual QString name() const = 0;

    // Recria fontes, cenas e canais a partir do projeto aberto.
    virtual void loadProject(const Project &project) = 0;

    virtual void setPreviewSource(InputId input) = 0;
    virtual void setProgramSource(InputId input) = 0;

    // Transição automática do preview para o program. Ao terminar, emite transitionFinished().
    virtual void startTransition(TransitionKind kind, int durationMs) = 0;
    // Posição manual da T-bar (0 a 1). Quem encerra a transição manual é o SwitcherController.
    virtual void setTransitionPosition(TransitionKind kind, double position) = 0;

    // slot de 0 a OverlayChannelCount-1; NoInput limpa o overlay.
    virtual void setOverlay(int slot, InputId input) = 0;
    virtual void setFadeToBlack(bool on) = 0;

    virtual void setRecording(bool on) = 0;
    virtual void setStreaming(bool on) = 0;

    virtual void setAudioVolume(int channel, double db) = 0;
    virtual void setAudioMuted(int channel, bool muted) = 0;

signals:
    void transitionProgress(double position);
    void transitionFinished();
    void statsUpdated(double fps, double renderMs, double cpuPercent, double gpuPercent);
    void audioLevels(int channel, double leftDb, double rightDb);
    // Falha que o operador precisa ver (ex.: câmera desconectada, transmissão caiu).
    void errorOccurred(const QString &message);
};

} // namespace take
