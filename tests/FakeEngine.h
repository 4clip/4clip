#pragma once

#include "Engine.h"

#include <QFileInfo>
#include <QHash>
#include <QList>
#include <QPair>
#include <QStringList>

namespace fourclip::test {

// Motor de teste: não anima nada sozinho. Guarda os comandos recebidos e deixa o
// teste decidir quando a transição avança ou termina.
class FakeEngine final : public Engine
{
    Q_OBJECT

public:
    using Engine::Engine;

    QString name() const override { return QStringLiteral("Fake"); }

    void loadProject(const Project &project) override { loadedProjects.append(project.name); }
    void addInput(const Input &input) override
    {
        addedInputs.append(input.id);
        lastAddedInput = input;
    }
    void updateInput(const Input &input) override { updatedInputs.append(input.id); }
    void removeInput(InputId input) override { removedInputs.append(input); }
    QList<DeviceInfo> devices(InputKind::Value kind) const override
    {
        ++deviceQueries;
        if (kind == InputKind::Camera)
            return fakeCameras;
        if (kind == InputKind::Screen)
            return {{QStringLiteral("display-1"), QStringLiteral("Tela 1")}};
        return {};
    }
    void setInputImage(InputId input, const ImageAdjust &image) override { imageCalls.append({input, image}); }
    void setInputPlacement(InputId input, const Placement &placement) override
    {
        placementCalls.append({input, placement});
    }
    void setInputFrameFit(InputId input, FrameFit fit) override { frameFitCalls.append({input, fit}); }
    QStringList cameraResolutions(const QString &device) const override
    {
        resolutionQueries.append(device);
        return fakeResolutions;
    }
    // Conta o pedido; a lista (fakeCameras) chega pela fila do Qt, como no Engine.
    void scanCameras() override
    {
        ++cameraScans;
        Engine::scanCameras();
    }
    void setInputAudio(InputId input, const InputAudio &audio) override { audioCalls.append({input, audio}); }
    void setInputMuted(InputId input, bool muted) override { inputMuteCalls.append({input, muted}); }
    void setInputStreamAudio(InputId input, bool receive) override { streamAudioCalls.append({input, receive}); }
    void setInputLayers(InputId input, const QList<InputLayer> &layers) override
    {
        layerCalls.append({input, layers});
    }
    void mediaCommand(InputId input, MediaCommand command) override { mediaCommands.append({input, command}); }
    void seekMedia(InputId input, int positionMs) override { seeks.append({input, positionMs}); }
    void setMediaLooping(InputId input, bool looping) override { loopingCalls.append({input, looping}); }
    void stepSequence(InputId input, int delta) override { sequenceSteps.append({input, delta}); }
    void setInputFrame(InputId input, const QString &imageFile) override { inputFrames.insert(input, imageFile); }
    void setInputFrameImage(InputId input, const QImage &image) override { frameImages.insert(input, image); }
    bool supportsFrameImages() const override { return frameImagesSupported; }
    void setInputWebPage(InputId input, const BrowserSource &page) override { webPages.insert(input, page); }
    bool supportsWebPages() const override { return webPagesSupported; }
    void reloadBrowser(InputId input) override { browserReloads.append(input); }
    void browserMouseMove(const DisplayTarget &page, const PagePointer &pointer) override
    {
        PageEvent event = pageEvent(PageEvent::Move, page);
        event.pointer = pointer;
        pageEvents.append(event);
    }
    void browserMouseLeave(const DisplayTarget &page) override { pageEvents.append(pageEvent(PageEvent::Leave, page)); }
    void browserMouseClick(const DisplayTarget &page, const PagePointer &pointer, const PageClick &click) override
    {
        PageEvent event = pageEvent(PageEvent::Click, page);
        event.pointer = pointer;
        event.click = click;
        pageEvents.append(event);
    }
    void browserMouseWheel(const DisplayTarget &page, const PagePointer &pointer, QPoint delta) override
    {
        PageEvent event = pageEvent(PageEvent::Wheel, page);
        event.pointer = pointer;
        event.wheel = delta;
        pageEvents.append(event);
    }
    void browserKey(const DisplayTarget &page, const PageKey &key) override
    {
        PageEvent event = pageEvent(PageEvent::Key, page);
        event.key = key;
        pageEvents.append(event);
    }
    void browserFocus(const DisplayTarget &page, bool focused) override
    {
        PageEvent event = pageEvent(PageEvent::Focus, page);
        event.focused = focused;
        pageEvents.append(event);
    }
    void setPreviewSource(InputId input) override { previewSource = input; }
    void setProgramSource(InputId input) override { programSource = input; }

    // Com `fallbackReason` preenchido, simula o motor que não abriu o tipo pedido e caiu para Fade.
    void startTransition(const TransitionSpec &spec) override
    {
        startedTransitions.append(spec);
        if (!fallbackReason.isEmpty())
            emit transitionFallback(fallbackReason);
        if (spec.kind == TransitionKind::Cut || spec.durationMs <= 0) {
            emit transitionProgress(1.0);
            emit transitionFinished();
        }
    }

    void setTransitionPosition(const TransitionSpec &spec, double position) override
    {
        manualSpecs.append(spec);
        manualPositions.append(position);
    }
    void preloadStingers(const QList<StingerSettings> &stingers) override { stingerPreloads.append(stingers); }
    void setOverlay(int slot, InputId input) override { overlayCalls.append({slot, input}); }
    void setFadeToBlack(bool on) override { fadeToBlack = on; }
    // Parar avisa o arquivo de setRecordingTarget como fechado (o último da gravação).
    void setRecording(bool on) override
    {
        const bool closing = recording && !on;
        recording = on;
        if (closing && acceptOutputs && !recordingTarget.path.isEmpty())
            emit recordingFileClosed(recordingTarget.path);
        if (acceptOutputs)
            emit recordingStateChanged(on);
    }
    // A gravação dividida fechou uma parte (por tempo ou tamanho).
    void closeRecordingPart(const QString &path) { emit recordingFileClosed(path); }
    // A gravação parou com erro (encoder, disco). Como o ObsEngine: o arquivo que ficou no disco
    // com conteúdo é avisado como fechado, antes do erro.
    void failRecording(const QString &error)
    {
        recording = false;
        if (QFileInfo(recordingTarget.path).size() > 0)
            emit recordingFileClosed(recordingTarget.path);
        emit errorOccurred(error);
        emit recordingStateChanged(false);
    }
    void setStreaming(bool on) override
    {
        streaming = on;
        if (acceptOutputs)
            emit streamingStateChanged(on);
    }
    void setStreamTargets(const QList<StreamTarget> &targets) override { streamTargets = targets; }
    void setRecordingTarget(const RecordingTarget &target) override { recordingTarget = target; }
    void startIsoRecording(const QList<IsoTarget> &targets, const OutputEncoding &encoding) override
    {
        isoStarts.append({targets, encoding});
        if (acceptOutputs)
            emit isoRecordingStateChanged(true);
    }
    void stopIsoRecording() override
    {
        ++isoStops;
        emit isoRecordingStateChanged(false);
    }
    void startReplayBuffer(int seconds, const OutputEncoding &encoding) override
    {
        replayStarts.append({seconds, encoding});
        if (acceptOutputs)
            emit replayBufferStateChanged(true);
    }
    // Como na libobs, o desligado chega depois (o teste chama confirmReplayStopped).
    void stopReplayBuffer() override { ++replayStops; }
    void confirmReplayStopped() { emit replayBufferStateChanged(false); }
    void saveReplay(const QString &path) override { replaySaves.append(path); }
    // Teste de desempenho: só guarda os pedidos (o teste emite os sinais do motor).
    void startPerformanceTest(const PerformanceTestRequest &request) override { performanceTests.append(request); }
    void cancelPerformanceTest() override
    {
        ++performanceCancels;
        if (answerPerformanceCancel)
            emit performanceTestFinished(false);
    }

    bool supportsDisplays() const override { return displays; }
    DisplayId createDisplay(WId, QSize, DisplayTarget) override
    {
        liveDisplays.append(++lastDisplay);
        return lastDisplay;
    }
    void destroyDisplay(DisplayId display) override { liveDisplays.removeAll(display); }
    void setAudioVolume(int channel, double db) override { volumeCalls.append({channel, db}); }
    void setAudioMuted(int channel, bool muted) override { muteCalls.append({channel, muted}); }
    QList<DeviceInfo> audioOutputDevices() const override { return outputDevices; }
    void addAudioChannel(const AudioChannel &channel) override { addedChannels.append(channel); }
    void updateAudioChannel(const AudioChannel &channel) override { updatedChannels.append(channel); }
    void removeAudioChannel(AudioChannelId channel) override { removedChannels.append(channel); }
    QList<AudioInputDevice> audioInputDevices() const override { return inputDevices; }
    bool supportsAlwaysOnInputAudio() const override { return alwaysOnAudio; }
    void startDeviceProbe(const QStringList &devices) override { probeCalls.append(devices); }
    void stopDeviceProbe() override { ++probeStops; }
    void setAudioSettings(const AudioSettings &settings) override { audioSettingsCalls.append(settings); }
    void reapplyAudioDevices(const QStringList &devices) override
    {
        ++reapplyMonitoringCalls;
        reapplyCalls.append(devices);
        for (const QString &device : devices) {
            if (!refusingDevices.contains(device))
                silentOutputs.removeIf([&](const AudioOutputRoute &route) { return route.device == device; });
        }
    }
    QList<AudioOutputRoute> silentAudioOutputs() const override { return silentOutputs; }
    void setAudioMixes(int channel, AudioMixes::Mask mixes) override { mixesCalls.append({channel, int(mixes)}); }
    void setAudioOutputs(const QList<AudioOutputRoute> &routes) override { outputsCalls.append(routes); }
    void setAudioSolo(const AudioOutputRoute &route, InputId input) override { soloCalls.append({route, input}); }
    int audioSampleRate() const override { return sampleRate; }
    void setDraftPreview(const Input &draft) override { draftPreviews.append(draft); }
    void clearDraftPreview() override { ++draftClears; }
    bool supportsDraftPreview() const override { return draftPreview; }
    bool supportsThumbnails() const override { return thumbnails; }
    void setThumbnailKeys(const QList<int> &keys) override { thumbnailKeys.append(keys); }
    void setMeteredInputs(const QList<InputId> &inputs) override { meteredInputs.append(inputs); }
    // Fica com o formato pedido, ou com o anterior se refuseVideoFormat (placa que não aceita).
    void setVideoFormat(const VideoFormat &format, const QList<Input> &inputs) override
    {
        videoFormatCalls.append({format, inputs});
        if (!refuseVideoFormat)
            videoFormat = format;
        emit videoFormatChanged(videoFormat);
    }

    // Fica com o processamento pedido, ou com o anterior se refuseVideoProcessing.
    void setVideoProcessing(const VideoProcessing &processing, const QList<Input> &inputs) override
    {
        videoProcessingCalls.append({processing, inputs});
        if (!refuseVideoProcessing)
            videoProcessing = processing;
        emit videoProcessingChanged(videoProcessing);
    }
    QString gpuName() const override { return QStringLiteral("GPU de teste"); }

    // NDI sem runtime pronto (`ndi`) também não é suportado, como no motor real.
    bool supportsEngineOutput(EngineOutputKind kind) const override
    {
        return !unsupportedOutputs.contains(kind) && (kind != EngineOutputKind::Ndi || ndi == RuntimeState::Ready);
    }
    RuntimeState ndiRuntime() const override { return ndi; }
    // Só registra: o teste emite ndiSourcesChanged à mão.
    void setNdiDiscovery(bool on) override { ndiDiscoveryCalls.append(on); }
    void startEngineOutput(int slot, const EngineOutputRequest &request) override
    {
        engineOutputStarts.append({slot, request});
        if (acceptOutputs)
            emit engineOutputStateChanged(slot, true);
    }
    void stopEngineOutput(int slot) override
    {
        engineOutputStops.append(slot);
        emit engineOutputStateChanged(slot, false);
    }

    // Conta-gotas: só registra o pedido; o teste responde com answerInputFrame.
    bool supportsInputFrames() const override { return rawFrames; }
    void requestInputFrame(InputId input) override { inputFrameRequests.append(input); }
    void answerInputFrame(InputId input, const QImage &image) { emit inputFrameReady(input, image); }

    // Simula o motor avançando e concluindo uma transição automática.
    void progress(double position) { emit transitionProgress(position); }
    void finish()
    {
        emit transitionProgress(1.0);
        emit transitionFinished();
    }

    QStringList loadedProjects;
    QList<InputId> addedInputs;
    Input lastAddedInput; // como o motor recebeu o último input criado
    QList<InputId> updatedInputs;
    QList<InputId> removedInputs;
    QList<QPair<InputId, ImageAdjust>> imageCalls;
    QList<QPair<InputId, Placement>> placementCalls;
    QList<QPair<InputId, FrameFit>> frameFitCalls;
    QStringList fakeResolutions;              // o que cameraResolutions devolve
    mutable QStringList resolutionQueries;    // os aparelhos consultados
    // O que devices(Camera) devolve (e o que scanCameras entrega).
    QList<DeviceInfo> fakeCameras{{QStringLiteral("cam-1"), QStringLiteral("Câmera 1")}};
    int cameraScans = 0;                      // pedidos de scanCameras
    mutable int deviceQueries = 0;            // leituras de devices() (enumerar o sistema na hora)
    QList<QPair<InputId, InputAudio>> audioCalls;
    QList<QPair<InputId, bool>> inputMuteCalls;
    QList<QPair<InputId, bool>> streamAudioCalls;
    QList<QPair<InputId, QList<InputLayer>>> layerCalls;
    QList<QPair<InputId, int>> sequenceSteps;
    QHash<InputId, QString> inputFrames;
    QHash<InputId, QImage> frameImages;     // setInputFrameImage, o último de cada input
    bool frameImagesSupported = false;      // true: finge o motor que recebe quadros em memória
    QHash<InputId, BrowserSource> webPages; // a última página de cada input de plugin
    bool webPagesSupported = false;         // true: finge a fonte web local (obs-browser)
    QList<InputId> browserReloads;
    // Mouse e teclado levados a uma página (browserMouse*, browserKey, browserFocus), em ordem.
    struct PageEvent
    {
        enum Type { Move, Leave, Click, Wheel, Key, Focus };
        Type type = Move;
        DisplayTarget page;
        PagePointer pointer;
        PageClick click;
        QPoint wheel;
        PageKey key;
        bool focused = false;
    };
    QList<PageEvent> pageEvents;
    static PageEvent pageEvent(PageEvent::Type type, const DisplayTarget &page)
    {
        PageEvent event;
        event.type = type;
        event.page = page;
        return event;
    }
    QList<QPair<InputId, MediaCommand>> mediaCommands;
    QList<QPair<InputId, int>> seeks;
    QList<QPair<InputId, bool>> loopingCalls;
    InputId previewSource = NoInput;
    InputId programSource = NoInput;
    QList<TransitionSpec> startedTransitions;
    QString fallbackReason;
    QList<TransitionSpec> manualSpecs; // a spec de cada setTransitionPosition
    QList<double> manualPositions;
    QList<QList<StingerSettings>> stingerPreloads; // cada preloadStingers, em ordem
    QList<QPair<int, InputId>> overlayCalls;
    QList<QPair<int, double>> volumeCalls;
    QList<QPair<int, bool>> muteCalls;
    QList<DeviceInfo> outputDevices{{QStringLiteral("usb-1-2"), QStringLiteral("Interface USB")}};
    QList<AudioSettings> audioSettingsCalls;
    int reapplyMonitoringCalls = 0; // reapplyAudioDevices: monitoramento e saídas
    QList<QStringList> reapplyCalls;      // os dispositivos de cada reapplyAudioDevices
    QList<AudioOutputRoute> silentOutputs; // saídas caladas; reapply as recria
    QStringList refusingDevices;           // nestes, recriar não adianta (continuam caladas)
    QList<QPair<int, int>> mixesCalls; // {canal, AudioMixes::Mask}
    QList<AudioChannel> addedChannels;    // addAudioChannel
    QList<AudioChannel> updatedChannels;  // updateAudioChannel
    QList<AudioChannelId> removedChannels; // removeAudioChannel
    QList<AudioInputDevice> inputDevices{
        {QStringLiteral("mac-mic"), QStringLiteral("Microfone do MacBook Pro"), 1, true, true},
        {QStringLiteral("scarlett"), QStringLiteral("Scarlett 2i2 USB"), 2, false, false}};
    QList<QStringList> probeCalls; // cada startDeviceProbe
    bool alwaysOnAudio = true;     // false: motor que não toca inputs fora do program
    int probeStops = 0;
    QList<QList<AudioOutputRoute>> outputsCalls;
    QList<QPair<AudioOutputRoute, InputId>> soloCalls; // setAudioSolo
    int sampleRate = DefaultAudioSampleRate;
    QList<Input> draftPreviews; // cada setDraftPreview recebido
    int draftClears = 0;
    bool draftPreview = false; // true: finge produzir a prévia do "Adicionar input"
    bool thumbnails = false;   // true: finge produzir miniaturas (o teste emite thumbnailReady)
    QList<QList<int>> thumbnailKeys; // cada setThumbnailKeys, em ordem
    QList<QList<InputId>> meteredInputs; // cada setMeteredInputs, em ordem (o teste emite inputAudioLevels)
    bool rawFrames = false;          // true: finge entregar quadros crus (conta-gotas)
    QList<InputId> inputFrameRequests;  // cada requestInputFrame, em ordem
    QList<QPair<VideoFormat, QList<Input>>> videoFormatCalls;
    VideoFormat videoFormat;
    bool refuseVideoFormat = false;
    QList<QPair<VideoProcessing, QList<Input>>> videoProcessingCalls;
    VideoProcessing videoProcessing;
    bool refuseVideoProcessing = false;
    QList<EngineOutputKind> unsupportedOutputs;
    RuntimeState ndi = RuntimeState::Ready; // o runtime do NDI que o motor diz ter
    QList<bool> ndiDiscoveryCalls;          // cada setNdiDiscovery, em ordem
    QList<QPair<int, EngineOutputRequest>> engineOutputStarts;
    QList<int> engineOutputStops;
    bool fadeToBlack = false;
    bool recording = false;
    bool streaming = false;
    QList<StreamTarget> streamTargets;
    QList<QPair<QList<IsoTarget>, OutputEncoding>> isoStarts;
    int isoStops = 0;
    QList<QPair<int, OutputEncoding>> replayStarts;
    int replayStops = 0;
    QStringList replaySaves;
    QList<PerformanceTestRequest> performanceTests;
    int performanceCancels = 0;
    bool answerPerformanceCancel = true; // false: o motor demora a confirmar o cancelamento
    RecordingTarget recordingTarget;
    bool displays = false; // true: finge desenhar em janelas nativas
    DisplayId lastDisplay = NoDisplay;
    QList<DisplayId> liveDisplays;
    // false simula uma saída que não consegue iniciar (disco cheio, sem internet).
    bool acceptOutputs = true;
};

} // namespace fourclip::test
