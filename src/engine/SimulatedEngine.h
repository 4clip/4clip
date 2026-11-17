#pragma once

#include "Engine.h"

#include <QElapsedTimer>
#include <QList>
#include <QTimer>

namespace take {

// Motor sem vídeo real: anima transições com timer e gera estatísticas e
// níveis de áudio plausíveis, para a interface ser desenvolvida sem a libobs.
class SimulatedEngine final : public Engine
{
    Q_OBJECT

public:
    explicit SimulatedEngine(QObject *parent = nullptr);

    QString name() const override;

    void loadProject(const Project &project) override;
    void addInput(const Input &) override {}
    void updateInput(const Input &) override {}
    void removeInput(InputId) override {}
    QList<DeviceInfo> devices(InputKind::Value kind) const override;
    void setPreviewSource(InputId) override {}
    void setProgramSource(InputId) override {}
    void startTransition(TransitionKind kind, int durationMs) override;
    void setTransitionPosition(TransitionKind kind, double position) override;
    void setOverlay(int, InputId) override {}
    void setFadeToBlack(bool) override {}
    // Sem saídas reais: confirma o pedido na hora.
    void setRecording(bool on) override { emit recordingStateChanged(on); }
    void setStreaming(bool on) override { emit streamingStateChanged(on); }
    void setAudioVolume(int, double) override {}
    void setAudioMuted(int channel, bool muted) override;

private:
    void tickTransition();
    void tickStats();
    void tickAudio();

    struct Meter
    {
        double left = -60.0;
        double right = -60.0;
        bool muted = false;
    };

    QTimer m_transitionTimer;
    QTimer m_statsTimer;
    QTimer m_audioTimer;
    QElapsedTimer m_transitionClock;
    int m_transitionMs = 0;
    QList<Meter> m_meters;
};

} // namespace take
