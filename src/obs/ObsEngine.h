#pragma once

#include "AudioSinkPort.h"
#include "Engine.h"

#include <QMutex>
#include <QTimer>

#include <memory>
#include <optional>

namespace fourclip {

class ObsPerformanceTest;

struct ObsEngineOptions
{
    // Taxa do áudio da libobs: só vale ao iniciar (SampleRateController).
    int audioSampleRate = DefaultAudioSampleRate;
    // Onde as mixagens tocam (buses com saída física, fones). Vazio: as do sistema
    // (systemAudioSinks). Os testes passam portas falsas.
    AudioSinkFactory audioSinks;
    // Onde procurar o runtime do NDI, em ordem. Vazio: NdiLibraryPaths::standard() (o app). Os
    // testes passam o runtime falso.
    QStringList ndiLibraries;
};

// Motor de vídeo real, sobre a libobs. Só traduz comandos do Engine em chamadas
// da libobs; as regras do switcher continuam nos controladores.
//
// Este cabeçalho não inclui nada da libobs (as peças ficam em ObsEngine::Parts):
// assim o moc e o main.cpp compilam como C++ comum em qualquer plataforma.
class ObsEngine final : public Engine
{
    Q_OBJECT

public:
    using Options = ObsEngineOptions;

    // nullptr se a libobs não iniciar; o motivo vem em `error`.
    static std::unique_ptr<ObsEngine> create(QString *error, const Options &options = {}, QObject *parent = nullptr);
    ~ObsEngine() override;

    QString name() const override;
    QString gpuName() const override;

    void loadProject(const Project &project) override;
    void setVideoFormat(const VideoFormat &format, const QList<Input> &inputs) override;
    void setVideoProcessing(const VideoProcessing &processing, const QList<Input> &inputs) override;
    void addInput(const Input &input) override;
    void updateInput(const Input &input) override;
    void removeInput(InputId input) override;
    QList<DeviceInfo> devices(InputKind::Value kind) const override;
    // Câmeras lidas fora da thread da interface (ObsCameraScan); as resoluções de cada uma ficam
    // guardadas para cameraResolutions e para a fábrica.
    void scanCameras() override;
    QStringList cameraResolutions(const QString &device) const override;
    void setInputImage(InputId input, const ImageAdjust &image) override;
    void setInputPlacement(InputId input, const Placement &placement) override;
    void setInputFrameFit(InputId input, FrameFit fit) override;
    void setInputAudio(InputId input, const InputAudio &audio) override;
    bool supportsAlwaysOnInputAudio() const override { return true; }
    void setInputMuted(InputId input, bool muted) override;
    void setInputStreamAudio(InputId input, bool receive) override;
    void setInputLayers(InputId input, const QList<InputLayer> &layers) override;
    void stepSequence(InputId input, int delta) override;
    void setInputFrame(InputId input, const QString &imageFile) override;
    void setInputFrameImage(InputId input, const QImage &image) override;
    bool supportsFrameImages() const override { return true; }
    // Navegador e páginas de plugin: ligados em ObsEngineBrowser.cpp.
    void setInputWebPage(InputId input, const BrowserSource &page) override;
    bool supportsWebPages() const override;
    void reloadBrowser(InputId input) override;
    void browserMouseMove(const DisplayTarget &page, const PagePointer &pointer) override;
    void browserMouseLeave(const DisplayTarget &page) override;
    void browserMouseClick(const DisplayTarget &page, const PagePointer &pointer, const PageClick &click) override;
    void browserMouseWheel(const DisplayTarget &page, const PagePointer &pointer, QPoint delta) override;
    void browserKey(const DisplayTarget &page, const PageKey &key) override;
    void browserFocus(const DisplayTarget &page, bool focused) override;
    void mediaCommand(InputId input, MediaCommand command) override;
    void seekMedia(InputId input, int positionMs) override;
    void setMediaLooping(InputId input, bool looping) override;
    void setPreviewSource(InputId input) override;
    void setProgramSource(InputId input) override;
    void startTransition(const TransitionSpec &spec) override;
    void setTransitionPosition(const TransitionSpec &spec, double position) override;
    void preloadStingers(const QList<StingerSettings> &stingers) override;
    void setOverlay(int slot, InputId input) override;
    void setFadeToBlack(bool on) override;
    void setRecording(bool on) override;
    void setStreaming(bool on) override;
    void setStreamTargets(const QList<StreamTarget> &targets) override;
    void setRecordingTarget(const RecordingTarget &target) override;
    void startIsoRecording(const QList<IsoTarget> &targets, const OutputEncoding &encoding) override;
    void stopIsoRecording() override;
    void startReplayBuffer(int seconds, const OutputEncoding &encoding) override;
    void stopReplayBuffer() override;
    void saveReplay(const QString &path) override;
    // Teste de desempenho: ObsPerformanceTest, ligado em ObsEnginePerformance.cpp.
    void startPerformanceTest(const PerformanceTestRequest &request) override;
    void cancelPerformanceTest() override;
    // Áudio: ligado em ObsEngineAudio.cpp.
    void setAudioVolume(AudioChannelId channel, double db) override;
    void setAudioMuted(AudioChannelId channel, bool muted) override;
    void setAudioMixes(AudioChannelId channel, AudioMixes::Mask mixes) override;
    void addAudioChannel(const AudioChannel &channel) override;
    void updateAudioChannel(const AudioChannel &channel) override;
    void removeAudioChannel(AudioChannelId channel) override;
    QList<AudioInputDevice> audioInputDevices() const override;
    void startDeviceProbe(const QStringList &devices) override;
    void stopDeviceProbe() override;
    QList<DeviceInfo> audioOutputDevices() const override;
    void setAudioSettings(const AudioSettings &settings) override;
    void setAudioOutputs(const QList<AudioOutputRoute> &routes) override;
    void setAudioSolo(const AudioOutputRoute &route, InputId input) override;
    void reapplyAudioDevices(const QStringList &devices) override;
    QList<AudioOutputRoute> silentAudioOutputs() const override;
    int audioSampleRate() const override;

    // NDI: ligado em ObsEngineNdi.cpp. O runtime é procurado ao iniciar (NdiRuntime) e o estado
    // sai por ndiRuntime(); com ele pronto, as saídas NDI vão pelo ObsNdiOutputs, a busca de
    // fontes pelo NdiDiscovery e o input NDI pela fonte fourclip_ndi_source (ObsNdiSource).
    // TODO(etapa 4): placa SDI/HDMI (plugin DeckLink) e câmera virtual (extensão de sistema do
    // macOS) ainda não vêm na libobs do 4clip. Sem suporte, a tela de Saídas mostra esses
    // destinos desligados e um pedido falha (estado false).
    bool supportsEngineOutput(EngineOutputKind kind) const override;
    void startEngineOutput(int slot, const EngineOutputRequest &request) override;
    void stopEngineOutput(int slot) override;
    RuntimeState ndiRuntime() const override;
    void setNdiDiscovery(bool on) override;

    bool supportsDisplays() const override { return true; }
    DisplayId createDisplay(WId nativeView, QSize pixelSize, DisplayTarget target) override;
    void resizeDisplay(DisplayId display, QSize pixelSize) override;
    void destroyDisplay(DisplayId display) override;
    void setDisplayEnabled(DisplayId display, bool enabled) override;

    bool supportsThumbnails() const override { return true; }
    void setThumbnailKeys(const QList<int> &keys) override;
    // Medidores por input: ligados em ObsEngineAudio.cpp (ObsInputMeters).
    void setMeteredInputs(const QList<InputId> &inputs) override;
    // Conta-gotas: ligado em ObsEngineInputFrame.cpp (ObsInputFrame).
    bool supportsInputFrames() const override { return true; }
    void requestInputFrame(InputId input) override;

    void setDraftPreview(const Input &draft) override;
    void clearDraftPreview() override;

private:
    struct Parts;

    explicit ObsEngine(QObject *parent);
    bool initialize(const Options &options, QString *error);
    void createSourceFactory();
    void createAudio(const AudioSinkFactory &sinks);
    // Runtime e saídas do NDI: ligados em ObsEngineNdi.cpp.
    void createNdiRuntime(const QStringList &libraries);
    void createNdiOutputs();
    // Program e preview nas fontes NDI (tally); depois de trocar um deles ou refazer fontes.
    void applyNdiTally();
    void reportEngineOutput(int slot, bool active, const QString &error);

    // Transições: ligadas em ObsEngineTransitions.cpp.
    struct PendingTransition
    {
        TransitionSpec spec;
        InputId destination = NoInput;
    };
    void createTransitions();
    void launchTransition(const PendingTransition &request);
    void retryPendingTransition();
    void cancelPendingTransition();
    void fallBackToFade(const PendingTransition &request);
    void runTransition(const TransitionSpec &spec, InputId destination);
    void finishTransition();
    void continuePreload();
    bool resetVideo(const VideoFormat &format);
    void rebuildSources(const QList<Input> &inputs);
    void setHardwareDecoding(bool on);
    void setScaleQuality(VideoProcessing::ScaleQuality quality);
    void retargetDisplays();
    // O que o 4clip desenha fora do program mudou (preview, grade, displays, rascunho, cenas).
    void refreshShown();
    // Cena com a página de um input ou do rascunho (sem posse); nullptr se não existe.
    struct obs_source *pageScene(const DisplayTarget &page) const;
    void createRecorder();
    void reportOutputState(void (Engine::*changed)(bool), bool active, const QString &error);
    void publishStats();
    // Mídias dos inputs e do rascunho: ligadas em ObsEngineMedia.cpp.
    void publishMedia();
    // Mídia de um input, ou da prévia do rascunho (DraftThumbnailKey); nullptr se não tem.
    struct obs_source *mediaSourceOf(InputId input) const;
    // Sinal dos inputs Stream e NDI e do rascunho: ligado em ObsEngineSignals.cpp.
    void publishSignals();
    void publishThumbnails();
    // Roda na thread de vídeo da libobs (OBS_TASK_GRAPHICS): ler a miniatura da GPU na thread da
    // interface espera o Present do Direct3D e trava o Windows.
    static void captureThumbnails(void *param);
    // Espera a captura enfileirada terminar (antes de refazer o vídeo e ao sair).
    void finishPendingThumbnails();
    void publishInputLevels();
    void publishProbeLevels();
    void applyAudioMode(InputId input, const InputAudio &audio);

    std::unique_ptr<Parts> m_obs;
    // Criado no primeiro teste. Depois de m_obs: sai antes do obs_shutdown. O deleter vem de
    // ObsEnginePerformance.cpp, então este arquivo não precisa do tipo completo.
    std::unique_ptr<ObsPerformanceTest, void (*)(ObsPerformanceTest *)> m_benchmark{nullptr, nullptr};
    VideoFormat m_format;
    VideoProcessing m_processing;
    RecordingTarget m_recordingTarget;
    InputId m_preview = NoInput;
    InputId m_program = NoInput; // só para o tally dos inputs NDI
    QTimer m_progressTimer;
    QTimer m_transitionWait; // stinger cujo vídeo ainda está abrindo
    QTimer m_preloadWait;    // stingers pré-carregados ainda abrindo
    std::optional<PendingTransition> m_pendingTransition;
    QTimer m_statsTimer;
    QTimer m_mediaTimer;
    QTimer m_thumbnailTimer;
    QMutex m_thumbnailMutex;
    bool m_thumbnailBusy = false; // uma captura já está na fila da thread de vídeo
    QTimer m_channelMeterTimer; // medidores dos canais do mixer, em lote
    QTimer m_meterTimer; // medidores por input, só com pedido
    QTimer m_probeTimer; // escuta de aparelhos (Novo canal de áudio), só enquanto ligada
};

} // namespace fourclip
