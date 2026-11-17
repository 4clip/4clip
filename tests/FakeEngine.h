#pragma once

#include "Engine.h"

#include <QList>
#include <QPair>
#include <QStringList>

namespace take::test {

// Motor de teste: não anima nada sozinho. Guarda os comandos recebidos e deixa o
// teste decidir quando a transição avança ou termina.
class FakeEngine final : public Engine
{
    Q_OBJECT

public:
    using Engine::Engine;

    QString name() const override { return QStringLiteral("Fake"); }

    void loadProject(const Project &project) override { loadedProjects.append(project.name); }
    void setPreviewSource(InputId input) override { previewSource = input; }
    void setProgramSource(InputId input) override { programSource = input; }

    void startTransition(TransitionKind kind, int durationMs) override
    {
        startedTransitions.append({kind, durationMs});
        if (kind == TransitionKind::Cut || durationMs <= 0) {
            emit transitionProgress(1.0);
            emit transitionFinished();
        }
    }

    void setTransitionPosition(TransitionKind, double position) override { manualPositions.append(position); }
    void setOverlay(int slot, InputId input) override { overlayCalls.append({slot, input}); }
    void setFadeToBlack(bool on) override { fadeToBlack = on; }
    void setRecording(bool on) override
    {
        recording = on;
        if (acceptOutputs)
            emit recordingStateChanged(on);
    }
    void setStreaming(bool on) override
    {
        streaming = on;
        if (acceptOutputs)
            emit streamingStateChanged(on);
    }
    void setAudioVolume(int channel, double db) override { volumeCalls.append({channel, db}); }
    void setAudioMuted(int channel, bool muted) override { muteCalls.append({channel, muted}); }

    // Simula o motor avançando e concluindo uma transição automática.
    void progress(double position) { emit transitionProgress(position); }
    void finish()
    {
        emit transitionProgress(1.0);
        emit transitionFinished();
    }

    QStringList loadedProjects;
    InputId previewSource = NoInput;
    InputId programSource = NoInput;
    QList<QPair<TransitionKind, int>> startedTransitions;
    QList<double> manualPositions;
    QList<QPair<int, InputId>> overlayCalls;
    QList<QPair<int, double>> volumeCalls;
    QList<QPair<int, bool>> muteCalls;
    bool fadeToBlack = false;
    bool recording = false;
    bool streaming = false;
    // false simula uma saída que não consegue iniciar (disco cheio, sem internet).
    bool acceptOutputs = true;
};

} // namespace take::test
