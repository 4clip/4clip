#pragma once

#include "Engine.h"
#include "SequenceCursor.h"
#include "SimulatedAudioMixer.h"
#include "SimulatedInputMeters.h"
#include "SimulatedPerformanceTest.h"
#include "SimulatedSignals.h"

#include <QElapsedTimer>
#include <QHash>
#include <QImage>
#include <QList>
#include <QTimer>

namespace fourclip {

// Motor sem vídeo real: anima transições com timer e gera estatísticas e
// níveis de áudio plausíveis, para a interface ser desenvolvida sem a libobs.
class SimulatedEngine final : public Engine
{
    Q_OBJECT

public:
    explicit SimulatedEngine(QObject *parent = nullptr);

    QString name() const override;
    QString gpuName() const override;

    void loadProject(const Project &project) override;
    void addInput(const Input &input) override { track(input); }
    void updateInput(const Input &input) override { track(input); }
    void removeInput(InputId input) override;
    void stepSequence(InputId input, int delta) override;
    QList<DeviceInfo> devices(InputKind::Value kind) const override;
    QStringList cameraResolutions(const QString &device) const override;
    QList<DeviceInfo> audioOutputDevices() const override;
    void setPreviewSource(InputId) override {}
    void setProgramSource(InputId) override {}
    void startTransition(const TransitionSpec &spec) override;
    void setTransitionPosition(const TransitionSpec &spec, double position) override;
    // Sem vídeo de verdade não há o que abrir: só registra no log.
    void preloadStingers(const QList<StingerSettings> &stingers) override;
    void setOverlay(int, InputId) override {}
    void setFadeToBlack(bool) override {}
    // Sem saídas reais: confirma o pedido na hora. Nenhum arquivo é criado, mas o fim avisa o
    // caminho pedido como fechado (quem envia para a nuvem confere se ele existe).
    void setRecording(bool on) override;
    void setRecordingTarget(const RecordingTarget &target) override { m_recordingPath = target.path; }
    void setStreaming(bool on) override { emit streamingStateChanged(on); }
    // MultiCorder e replay só de estado: nenhum arquivo é criado (o replay "salvo" avisa o
    // caminho pedido, para a interface mostrar o aviso).
    void startIsoRecording(const QList<IsoTarget> &targets, const OutputEncoding &) override;
    void stopIsoRecording() override;
    void startReplayBuffer(int, const OutputEncoding &) override { setReplayBuffer(true); }
    void stopReplayBuffer() override { setReplayBuffer(false); }
    void saveReplay(const QString &path) override;
    // Números fixos e rápidos (SimulatedPerformanceTest), para a tela funcionar sem a libobs.
    void startPerformanceTest(const PerformanceTestRequest &request) override { m_performanceTest->start(request); }
    void cancelPerformanceTest() override { m_performanceTest->cancel(); }
    // NDI e câmera virtual "funcionam" (confirmados logo depois); placa SDI não há.
    bool supportsEngineOutput(EngineOutputKind kind) const override;
    void startEngineOutput(int slot, const EngineOutputRequest &request) override;
    void stopEngineOutput(int slot) override;
    // Finge o NDI instalado, para a tela de Saídas funcionar sem a libobs. setNdiRuntime muda o
    // estado fingido (capturas da tela sem o NDI; ver FOURCLIP_SIMULATED_NDI no main.cpp).
    RuntimeState ndiRuntime() const override { return m_ndiRuntime; }
    void setNdiRuntime(RuntimeState state) { m_ndiRuntime = state; }
    // Duas fontes fixas e plausíveis na rede, na fila do Qt, enquanto a busca estiver ligada.
    void setNdiDiscovery(bool on) override;
    void setAudioVolume(AudioChannelId, double) override {}
    void setAudioMuted(AudioChannelId channel, bool muted) override { m_audio.setMuted(channel, muted); }
    void addAudioChannel(const AudioChannel &channel) override { m_audio.add(channel); }
    void removeAudioChannel(AudioChannelId channel) override { m_audio.remove(channel); }
    QList<AudioInputDevice> audioInputDevices() const override { return SimulatedAudioMixer::devices(); }
    void startDeviceProbe(const QStringList &devices) override { m_audio.setProbed(devices.mid(0, MaxProbedDevices)); }
    void stopDeviceProbe() override { m_audio.setProbed({}); }
    // Prévia do "Adicionar input": um quadro desenhado (SimulatedDraftFrame) na miniatura
    // DraftThumbnailKey; as outras miniaturas continuam sem quadro (placeholders do QML).
    void setDraftPreview(const Input &draft) override;
    void clearDraftPreview() override;
    bool supportsDraftPreview() const override { return true; }
    void setThumbnailKeys(const QList<int> &keys) override;
    void setMeteredInputs(const QList<InputId> &inputs) override { m_inputMeters.setInputs(inputs); }
    // Sem som de verdade, mas a tela do "Sempre ligado" funciona como com a libobs.
    bool supportsAlwaysOnInputAudio() const override { return true; }
    // Conta-gotas: um fundo verde de estúdio com uma silhueta, para escolher a cor sem a libobs.
    bool supportsInputFrames() const override { return true; }
    void requestInputFrame(InputId input) override;
    // Sem página de verdade (supportsWebPages false): mouse e teclado só vão para o log.
    void browserMouseMove(const DisplayTarget &page, const PagePointer &pointer) override;
    void browserMouseLeave(const DisplayTarget &page) override;
    void browserMouseClick(const DisplayTarget &page, const PagePointer &pointer, const PageClick &click) override;
    void browserMouseWheel(const DisplayTarget &page, const PagePointer &pointer, QPoint delta) override;
    void browserKey(const DisplayTarget &page, const PageKey &key) override;
    void browserFocus(const DisplayTarget &page, bool focused) override;

private:
    // Lista e Slides: só a posição (sem mídia de verdade), para a interface funcionar; Stream:
    // o sinal (SimulatedSignals).
    void track(const Input &input);
    void trackSequence(const Input &input);
    void setReplayBuffer(bool on);
    void tickTransition();
    void tickStats();
    void tickAudio();

    QTimer m_transitionTimer;
    QTimer m_statsTimer;
    QTimer m_audioTimer;
    QElapsedTimer m_transitionClock;
    int m_transitionMs = 0;
    bool m_replayBuffer = false;
    QList<InputId> m_isoInputs; // inputs com ISO gravando (só o estado)
    QString m_recordingPath;
    bool m_recording = false;
    bool m_ndiDiscovery = false;
    RuntimeState m_ndiRuntime = RuntimeState::Ready;
    SimulatedAudioMixer m_audio;
    QHash<InputId, SequenceCursor> m_sequences;
    SimulatedPerformanceTest *m_performanceTest = new SimulatedPerformanceTest(this);
    SimulatedSignals *m_signals = new SimulatedSignals(this);
    SimulatedInputMeters m_inputMeters;
    QImage m_draftFrame; // nulo sem prévia
};

} // namespace fourclip
