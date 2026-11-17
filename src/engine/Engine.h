#pragma once

#include "Input.h"
#include "Project.h"

#include <QObject>
#include <QSize>
#include <QString>
#include <QWindow>

namespace take {

enum class TransitionKind {
    Cut,
    Fade,
    Merge,
    Wipe,
    Stinger,
};

// O que uma superfície de vídeo mostra.
struct DisplayTarget
{
    enum class Kind {
        Preview, // o input em preview
        Program, // a saída final: program + overlays + FTB
        Input,   // um input específico (miniaturas, multiview)
    };

    Kind kind = Kind::Program;
    InputId input = NoInput;
};

using DisplayId = int;
inline constexpr DisplayId NoDisplay = 0;

// Interface do motor de vídeo e áudio.
//
// Os controladores decidem o estado do switcher; o motor só executa os comandos
// e informa progresso, estatísticas, níveis e o estado real das saídas. Nenhuma
// regra de negócio mora aqui, para que trocar o motor não mude o comportamento do app.
//
// Implementações: SimulatedEngine, ObsEngine (libobs) e FakeEngine (testes).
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

    // Pedidos. O estado real chega por recordingStateChanged/streamingStateChanged,
    // porque iniciar uma saída pode falhar (disco cheio, chave inválida, sem internet).
    virtual void setRecording(bool on) = 0;
    virtual void setStreaming(bool on) = 0;

    virtual void setAudioVolume(int channel, double db) = 0;
    virtual void setAudioMuted(int channel, bool muted) = 0;

    // Superfícies de vídeo nativas. Motores que não desenham vídeo (simulado, testes)
    // ficam com estes padrões e a interface mostra placeholders.
    virtual bool supportsDisplays() const { return false; }
    virtual DisplayId createDisplay(WId nativeView, QSize pixelSize, DisplayTarget target)
    {
        Q_UNUSED(nativeView)
        Q_UNUSED(pixelSize)
        Q_UNUSED(target)
        return NoDisplay;
    }
    virtual void resizeDisplay(DisplayId display, QSize pixelSize)
    {
        Q_UNUSED(display)
        Q_UNUSED(pixelSize)
    }
    virtual void destroyDisplay(DisplayId display) { Q_UNUSED(display) }

signals:
    void transitionProgress(double position);
    void transitionFinished();
    void recordingStateChanged(bool active);
    void streamingStateChanged(bool active);
    // fps, tempo de render e CPU medidos; GPU < 0 quando o motor não sabe medir.
    void statsUpdated(double fps, double renderMs, double cpuPercent, double gpuPercent);
    void audioLevels(int channel, double leftDb, double rightDb);
    // Falha que o operador precisa ver (ex.: câmera desconectada, transmissão caiu).
    void errorOccurred(const QString &message);
};

} // namespace take
