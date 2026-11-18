#include "ObsEngine.h"

#include "Logging.h"
#include "MacDevices.h"
#include "ObsAudioMixer.h"
#include "ObsDeviceGate.h"
#include "ObsDisplays.h"
#include "ObsDraftPreview.h"
#include "ObsInputScenes.h"
#include "ObsIsoRecorder.h"
#include "ObsLoudness.h"
#include "ObsMediaMonitor.h"
#include "ObsProgramBus.h"
#include "ObsProgramEncoders.h"
#include "ObsRecorder.h"
#include "ObsReplayBuffer.h"
#include "ObsRuntime.h"
#include "ObsStreamer.h"
#include "ObsSourceFactory.h"
#include "ObsThumbnails.h"
#include "ObsVideoReset.h"
#include "VideoFormats.h"

#include <QStringList>

#include <functional>
#include <utility>

#include <util/platform.h>

namespace take {

namespace {

constexpr int ProgressIntervalMs = 16;
constexpr int StatsIntervalMs = 1000;
constexpr double UnknownGpu = -1.0;
constexpr int ThumbnailIntervalMs = 100; // 10 quadros por segundo bastam para a grade
const QSize ThumbnailSize(320, 180);
constexpr int FadeToBlackMs = 500;
constexpr int MediaPollIntervalMs = 250; // tempo restante e barra de progresso fluidos o bastante

} // namespace

// Peças da libobs. A ordem dos membros importa: são destruídos de baixo para cima e o
// runtime (obs_shutdown) precisa ser o último, depois de soltas todas as fontes.
struct ObsEngine::Parts
{
    ObsRuntime runtime;
    std::unique_ptr<ObsSourceFactory> factory;
    ObsInputScenes scenes;
    std::unique_ptr<ObsProgramBus> bus;
    ObsDisplays displays;
    ObsDraftPreview draft{factory, displays}; // prévia do "Adicionar input", fora de `scenes`
    std::unique_ptr<ObsThumbnails> thumbnails;
    std::unique_ptr<ObsAudioMixer> audio;
    ObsProgramEncoders encoders; // gravação, replay e MultiCorder seguram referências
    std::unique_ptr<ObsRecorder> recorder;
    std::unique_ptr<ObsStreamer> streamer;
    std::unique_ptr<ObsIsoRecorder> iso;     // views seguram cenas: sai antes das cenas
    std::unique_ptr<ObsReplayBuffer> replay;
    std::unique_ptr<ObsVideoReset> video;
    std::unique_ptr<ObsLoudness> loudness;
    ObsMediaMonitor media;
    os_cpu_usage_info_t *cpuUsage = nullptr;

    ~Parts()
    {
        if (cpuUsage)
            os_cpu_usage_info_destroy(cpuUsage);
    }
};

std::unique_ptr<ObsEngine> ObsEngine::create(QString *error, QObject *parent)
{
    std::unique_ptr<ObsEngine> engine(new ObsEngine(parent));
    if (!engine->initialize(error))
        return nullptr;
    return engine;
}

ObsEngine::ObsEngine(QObject *parent)
    : Engine(parent)
    , m_obs(std::make_unique<Parts>())
{
    m_progressTimer.setInterval(ProgressIntervalMs);
    connect(&m_progressTimer, &QTimer::timeout, this, [this] { emit transitionProgress(m_obs->bus->position()); });

    m_statsTimer.setInterval(StatsIntervalMs);
    connect(&m_statsTimer, &QTimer::timeout, this, &ObsEngine::publishStats);

    m_thumbnailTimer.setInterval(ThumbnailIntervalMs);
    connect(&m_thumbnailTimer, &QTimer::timeout, this, &ObsEngine::publishThumbnails);

    m_mediaTimer.setInterval(MediaPollIntervalMs);
    connect(&m_mediaTimer, &QTimer::timeout, this, &ObsEngine::publishMedia);

    m_blackFade.setDuration(FadeToBlackMs);
    m_blackFade.setEasingCurve(QEasingCurve::InOutQuad);
    connect(&m_blackFade, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &level) { m_obs->bus->setBlackLevel(level.toDouble()); });
}

ObsEngine::~ObsEngine()
{
    // Para os timers antes de soltar as peças que eles consultam.
    m_progressTimer.stop();
    m_statsTimer.stop();
    m_mediaTimer.stop();
    m_thumbnailTimer.stop();
    m_blackFade.stop();
}

bool ObsEngine::initialize(QString *error)
{
    if (!m_obs->runtime.start(ObsRuntime::Paths::fromBundle(), m_format, error))
        return false;

    m_obs->factory = std::make_unique<ObsSourceFactory>();
    m_obs->scenes.setCallbacks(
        [this](InputId input, int index, int count) { emit sequencePositionChanged(input, index, count); },
        [this](const QString &message) { emit errorOccurred(message); });
    // Callbacks da libobs chegam em outras threads: tudo volta para a thread do Qt.
    m_obs->bus = std::make_unique<ObsProgramBus>(*m_obs->factory, m_format, [this] {
        QMetaObject::invokeMethod(this, &ObsEngine::finishTransition, Qt::QueuedConnection);
    });
    m_obs->thumbnails = std::make_unique<ObsThumbnails>(ThumbnailSize);
    m_obs->audio = std::make_unique<ObsAudioMixer>([this](int channel, double left, double right) {
        QMetaObject::invokeMethod(
            this, [this, channel, left, right] { emit audioLevels(channel, left, right); }, Qt::QueuedConnection);
    });
    createRecorder();

    m_obs->streamer = std::make_unique<ObsStreamer>([this](bool active, const QString &failure) {
        QMetaObject::invokeMethod(
            this, [this, active, failure] { reportOutputState(&Engine::streamingStateChanged, active, failure); },
            Qt::QueuedConnection);
    });

    m_obs->iso = std::make_unique<ObsIsoRecorder>(m_obs->encoders, ObsIsoRecorder::reportingTo(this));
    m_obs->replay = std::make_unique<ObsReplayBuffer>(m_obs->encoders, ObsReplayBuffer::reportingTo(this));
    m_obs->video = std::make_unique<ObsVideoReset>(ObsVideoReset::Parts{
        m_obs->runtime, *m_obs->replay, m_obs->encoders,
        [this] { return m_obs->recorder->active() || m_obs->streamer->active() || m_obs->iso->active(); }});
    m_obs->loudness = std::make_unique<ObsLoudness>([this](double momentary, double shortTerm) {
        QMetaObject::invokeMethod(
            this, [this, momentary, shortTerm] { emit programLoudness(momentary, shortTerm); }, Qt::QueuedConnection);
    });

    m_obs->cpuUsage = os_cpu_usage_info_start();
    m_statsTimer.start();
    m_mediaTimer.start();
    return true;
}

QString ObsEngine::name() const
{
    return QStringLiteral("libobs");
}

QString ObsEngine::gpuName() const
{
    return m_obs->runtime.rendererName();
}

void ObsEngine::loadProject(const Project &requested)
{
    const Project project = ObsDeviceGate::filter(requested);
    setHardwareDecoding(project.processing.hardwareDecoding);
    setScaleQuality(project.processing.scaleQuality);
    m_obs->iso->abort(); // os views do MultiCorder seguram as cenas que o rebuild solta
    const bool formatRefused = !resetVideo(project.format);
    m_obs->scenes.rebuild(project.inputs, *m_obs->factory, m_format);
    retargetDisplays(); // cenas novas: displays de um input deixam de mostrar a cena antiga
    const QStringList silent = m_obs->audio->load(project.audioChannels, project.audio);
    if (!silent.isEmpty())
        emit errorOccurred(tr("Sem dispositivo de áudio para: %1.").arg(silent.join(QStringLiteral(", "))));
    qCInfo(lcEngine) << "Projeto carregado na libobs:" << project.name << project.inputs.size() << "inputs";
    if (formatRefused)
        emit videoFormatChanged(m_format);
}

void ObsEngine::setVideoFormat(const VideoFormat &format, const QList<Input> &inputs)
{
    if (!VideoFormats::same(format, m_format) && resetVideo(format)) {
        rebuildSources(inputs);
        qCInfo(lcEngine) << "Formato de vídeo aplicado:" << m_format.label();
    }
    emit videoFormatChanged(m_format);
}

// O filtro troca nos itens das cenas, sem tirar nada do ar; a decodificação por hardware só
// vale ao criar a fonte, então os vídeos e as listas são refeitos (e recomeçam). Por isso a
// mesma trava da troca de formato: com uma saída da libobs ativa, nada muda.
void ObsEngine::setVideoProcessing(const VideoProcessing &processing, const QList<Input> &inputs)
{
    if (processing != m_processing && !m_obs->video->locked()) {
        const VideoProcessing previous = m_processing;
        setScaleQuality(processing.scaleQuality);
        setHardwareDecoding(processing.hardwareDecoding);
        for (const Input &input : inputs) {
            if (m_processing.needsNewSource(input.kind, previous))
                updateInput(input);
        }
        qCInfo(lcEngine) << "Processamento de vídeo aplicado:" << m_processing.toMap();
    } else if (processing != m_processing) {
        emit errorOccurred(tr("O processamento não muda com gravação ou transmissão ativa."));
    }
    emit videoProcessingChanged(m_processing);
}

// Mesmas cenas (program, preview, overlays e displays continuam apontando para elas); só as
// fontes de dentro são refeitas, com o tamanho novo.
void ObsEngine::rebuildSources(const QList<Input> &inputs)
{
    for (const Input &input : inputs)
        updateInput(input);
}

// Vale para as fontes criadas daqui em diante (loadProject, rebuildSources, inputs novos).
void ObsEngine::setHardwareDecoding(bool on)
{
    m_processing.hardwareDecoding = on;
    m_obs->factory->setHardwareDecoding(on);
}

void ObsEngine::setScaleQuality(VideoProcessing::ScaleQuality quality)
{
    m_processing.scaleQuality = quality;
    m_obs->scenes.setScaleQuality(quality);
}

// Devolve se `format` ficou valendo. Na recusa (ObsVideoReset), o formato anterior continua e
// o motivo vai para o operador.
bool ObsEngine::resetVideo(const VideoFormat &format)
{
    if (VideoFormats::same(format, m_format))
        return true;
    cancelPerformanceTest(); // a saída do teste seguraria o vídeo (obs_reset_video recusaria)
    QString error;
    if (!m_obs->video->apply(format, &m_format, &error)) {
        emit errorOccurred(error);
        return false;
    }
    m_obs->bus->setFormat(m_format);
    return true;
}

void ObsEngine::setDraftPreview(const Input &draft)
{
    m_obs->draft.show(draft, m_format);
}

void ObsEngine::clearDraftPreview()
{
    m_obs->draft.clear();
}

void ObsEngine::retargetDisplays()
{
    m_obs->displays.retarget([this](InputId input) { return m_obs->scenes.sceneSource(input); });
}

void ObsEngine::addInput(const Input &input)
{
    m_obs->scenes.add(ObsDeviceGate::filter(input), *m_obs->factory, m_format);
    retargetDisplays();
}

void ObsEngine::updateInput(const Input &input)
{
    m_obs->scenes.update(ObsDeviceGate::filter(input), *m_obs->factory, m_format);
}

void ObsEngine::removeInput(InputId input)
{
    // O controlador já tirou o input do ar; se for o preview, os displays param de desenhá-lo.
    if (input == m_preview)
        setPreviewSource(NoInput);
    m_obs->iso->dropInput(input); // o view do ISO seguraria a cena (e a câmera) do input
    m_obs->scenes.remove(input);
    retargetDisplays(); // solta a cena (e a câmera dela) que um display do input ainda segurava
}

QList<DeviceInfo> ObsEngine::devices(InputKind::Value kind) const
{
    return MacDevices::forKind(kind);
}

void ObsEngine::setInputImage(InputId input, const ImageAdjust &image)
{
    m_obs->scenes.setImage(input, image);
}

void ObsEngine::setInputPlacement(InputId input, const Placement &placement)
{
    m_obs->scenes.setPlacement(input, placement, m_format);
}

void ObsEngine::setInputAudio(InputId input, const InputAudio &audio)
{
    m_obs->scenes.setAudio(input, audio);
}

void ObsEngine::setInputLayers(InputId input, const QList<InputLayer> &layers)
{
    m_obs->scenes.setLayers(input, layers, m_format);
}

void ObsEngine::setInputFrame(InputId input, const QString &imageFile)
{
    m_obs->scenes.setFrame(input, imageFile);
}

void ObsEngine::stepSequence(InputId input, int delta)
{
    m_obs->scenes.stepSequence(input, delta);
}

void ObsEngine::setPreviewSource(InputId input)
{
    m_preview = input;
    m_obs->displays.setPreview(m_obs->scenes.sceneSource(input));
}

void ObsEngine::setProgramSource(InputId input)
{
    m_obs->bus->setProgram(m_obs->scenes.sceneSource(input));
}

void ObsEngine::startTransition(TransitionKind kind, int durationMs)
{
    // O destino é sempre o preview: o controlador já decidiu que a transição pode acontecer.
    obs_source_t *destination = m_obs->scenes.sceneSource(m_preview);
    const bool animated = kind != TransitionKind::Cut && durationMs > 0;

    if (animated && m_obs->bus->startAuto(kind, durationMs, destination)) {
        emit transitionProgress(0.0);
        m_progressTimer.start();
        return;
    }
    m_obs->bus->setProgram(destination);
    finishTransition();
}

void ObsEngine::setTransitionPosition(TransitionKind kind, double position)
{
    m_obs->bus->setManual(kind, position, m_obs->scenes.sceneSource(m_preview));
}

void ObsEngine::setOverlay(int slot, InputId input)
{
    m_obs->bus->setOverlay(slot, m_obs->scenes.sceneSource(input));
}

void ObsEngine::setFadeToBlack(bool on)
{
    // Parte do nível atual: apertar FTB no meio do fade inverte o caminho sem pular.
    const bool running = m_blackFade.state() == QAbstractAnimation::Running;
    const QVariant current = running ? m_blackFade.currentValue() : QVariant(on ? 0.0 : 1.0);
    m_blackFade.stop();
    m_blackFade.setStartValue(current);
    m_blackFade.setEndValue(on ? 1.0 : 0.0);
    m_blackFade.start();
}

void ObsEngine::setRecording(bool on)
{
    if (!on) {
        m_obs->recorder->stop();
        return;
    }
    QString error;
    if (!m_obs->recorder->start(m_recordingTarget, &error)) {
        emit errorOccurred(error);
        emit recordingStateChanged(false);
    }
}

void ObsEngine::setStreaming(bool on)
{
    if (!on) {
        m_obs->streamer->stop();
        return;
    }
    QString error;
    const bool started = m_obs->streamer->start(&error);
    if (!error.isEmpty())
        emit errorOccurred(error);
    if (!started)
        emit streamingStateChanged(false);
}

void ObsEngine::setRecordingTarget(const RecordingTarget &target)
{
    m_recordingTarget = target;
}

void ObsEngine::setStreamTargets(const QList<StreamTarget> &targets)
{
    m_obs->streamer->setTargets(targets);
}

void ObsEngine::startIsoRecording(const QList<IsoTarget> &targets, const OutputEncoding &encoding)
{
    m_obs->iso->start(targets, encoding, [this](InputId input) { return m_obs->scenes.sceneSource(input); });
}

void ObsEngine::stopIsoRecording()
{
    m_obs->iso->stop();
}

void ObsEngine::startReplayBuffer(int seconds, const OutputEncoding &encoding)
{
    m_obs->replay->start(seconds, encoding);
}

void ObsEngine::stopReplayBuffer()
{
    m_obs->replay->stop();
}

void ObsEngine::saveReplay(const QString &path)
{
    m_obs->replay->save(path);
}

void ObsEngine::setAudioVolume(int channel, double db)
{
    m_obs->audio->setVolume(channel, db);
}

void ObsEngine::setAudioMuted(int channel, bool muted)
{
    m_obs->audio->setMuted(channel, muted);
}

QList<DeviceInfo> ObsEngine::audioOutputDevices() const
{
    return ObsAudioMixer::outputDevices();
}

void ObsEngine::setAudioSettings(const AudioSettings &settings)
{
    m_obs->audio->setSettings(settings);
}

void ObsEngine::reapplyAudioMonitoring()
{
    m_obs->audio->reapplyMonitoring();
}

void ObsEngine::setThumbnailKeys(const QList<int> &keys)
{
    m_obs->thumbnails->setKeys(keys);
    if (m_obs->thumbnails->isEmpty())
        m_thumbnailTimer.stop();
    else if (!m_thumbnailTimer.isActive())
        m_thumbnailTimer.start();
}

DisplayId ObsEngine::createDisplay(WId nativeView, QSize pixelSize, DisplayTarget target)
{
    return m_obs->displays.create(nativeView, pixelSize, target, m_obs->scenes.sceneSource(target.input));
}

void ObsEngine::resizeDisplay(DisplayId display, QSize pixelSize)
{
    m_obs->displays.resize(display, pixelSize);
}

void ObsEngine::destroyDisplay(DisplayId display)
{
    m_obs->displays.destroy(display);
}

void ObsEngine::setDisplayEnabled(DisplayId display, bool enabled)
{
    m_obs->displays.setEnabled(display, enabled);
}

void ObsEngine::finishTransition()
{
    m_progressTimer.stop();
    emit transitionProgress(1.0);
    emit transitionFinished();
}

// Gravação do program. Os callbacks chegam em threads da libobs: os sinais saem daqui, na
// thread do Qt (a parte da gravação dividida, depois da espera que o ObsRecorder pede).
void ObsEngine::createRecorder()
{
    const auto later = [this](std::function<void()> task) {
        QMetaObject::invokeMethod(this, std::move(task), Qt::QueuedConnection);
    };
    ObsRecorder::Callbacks callbacks;
    callbacks.onState = [=, this](bool on, const QString &error) {
        later([=, this] { reportOutputState(&Engine::recordingStateChanged, on, error); });
    };
    callbacks.onFileClosed = [=, this](const QString &path, int settleMs) {
        later([=, this] { QTimer::singleShot(settleMs, this, [=, this] { emit recordingFileClosed(path); }); });
    };
    m_obs->recorder = std::make_unique<ObsRecorder>(m_obs->encoders, std::move(callbacks));
}

// Gravação ou transmissão mudou de estado (e, se parou por falha, o motivo vai antes).
void ObsEngine::reportOutputState(void (Engine::*changed)(bool), bool active, const QString &error)
{
    if (!error.isEmpty())
        emit errorOccurred(error);
    emit (this->*changed)(active);
}

void ObsEngine::publishStats()
{
    const double fps = obs_get_active_fps();
    const double renderMs = static_cast<double>(obs_get_average_frame_time_ns()) / 1'000'000.0;
    const double cpu = m_obs->cpuUsage ? os_cpu_usage_info_query(m_obs->cpuUsage) : 0.0;
    emit statsUpdated(fps, renderMs, cpu, UnknownGpu);

    OutputStats output = m_obs->streamer->stats();
    output.laggedFrames = obs_get_lagged_frames();
    emit outputStatsUpdated(output);
}

void ObsEngine::publishMedia()
{
    for (const ObsMediaMonitor::Report &report : m_obs->media.poll(m_obs->scenes.mediaSources()))
        emit mediaStatusChanged(report.input, report.positionMs, report.durationMs, int(report.state));
}

void ObsEngine::mediaCommand(InputId input, MediaCommand command)
{
    if (obs_source_t *source = m_obs->scenes.mediaSource(input))
        ObsMediaMonitor::command(source, command);
}

void ObsEngine::seekMedia(InputId input, int positionMs)
{
    if (obs_source_t *source = m_obs->scenes.mediaSource(input))
        ObsMediaMonitor::seek(source, positionMs);
}

void ObsEngine::publishThumbnails()
{
    const auto sourceFor = [this](int key) {
        if (key == DraftThumbnailKey)
            return m_obs->draft.source();
        return m_obs->scenes.sceneSource(key == PreviewThumbnailKey ? m_preview : key);
    };
    for (const auto &[key, image] : m_obs->thumbnails->capture(sourceFor))
        emit thumbnailReady(key, image);
}

} // namespace take
