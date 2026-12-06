#include "ObsEngine.h"

#include "Logging.h"
#include "ObsPlatform.h"
#include "PlatformDevices.h"
#include "ObsDeviceGate.h"
#include "ObsEngineParts.h"
#include "ObsMediaMonitor.h"
#include "ObsScaleFilter.h"
#include "VideoFormats.h"

#include <QGuiApplication>
#include <QHash>
#include <QScreen>
#include <QStringList>

#include <obs.h>

#include <functional>
#include <memory>
#include <utility>

namespace fourclip {

namespace {

constexpr int ProgressIntervalMs = 16;
constexpr int TransitionWaitIntervalMs = 10; // o vídeo do stinger abrindo: confere a cada quadro
constexpr int StatsIntervalMs = 1000;
constexpr double UnknownGpu = -1.0;
constexpr int FadeToBlackMs = 500;
constexpr int MediaPollIntervalMs = 250; // tempo restante e barra de progresso fluidos o bastante

// Densidade da tela principal, para o tamanho das miniaturas (1 sem tela: testes, offscreen).
double screenPixelRatio()
{
    const QScreen *screen = QGuiApplication::primaryScreen();
    return screen ? screen->devicePixelRatio() : 1.0;
}

} // namespace

std::unique_ptr<ObsEngine> ObsEngine::create(QString *error, const Options &options, QObject *parent)
{
    std::unique_ptr<ObsEngine> engine(new ObsEngine(parent));
    if (!engine->initialize(options, error))
        return nullptr;
    return engine;
}

ObsEngine::ObsEngine(QObject *parent)
    : Engine(parent)
    , m_obs(std::make_unique<Parts>())
{
    m_progressTimer.setInterval(ProgressIntervalMs);
    connect(&m_progressTimer, &QTimer::timeout, this, [this] { emit transitionProgress(m_obs->bus->position()); });
    m_transitionWait.setInterval(TransitionWaitIntervalMs);
    connect(&m_transitionWait, &QTimer::timeout, this, &ObsEngine::retryPendingTransition);

    m_statsTimer.setInterval(StatsIntervalMs);
    connect(&m_statsTimer, &QTimer::timeout, this, &ObsEngine::publishStats);

    m_thumbnailTimer.setInterval(ThumbnailRotation::CardIntervalMs);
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
    m_transitionWait.stop();
    m_preloadWait.stop();
    m_statsTimer.stop();
    m_mediaTimer.stop();
    m_thumbnailTimer.stop();
    m_channelMeterTimer.stop();
    m_meterTimer.stop();
    m_probeTimer.stop();
    m_blackFade.stop();
    // A captura em andamento ainda usa as miniaturas: as peças só saem depois dela.
    finishPendingThumbnails();
}

// A fila da libobs é em ordem: esta tarefa vazia só roda depois da captura pendente. Só a thread
// do Qt enfileira capturas (publishThumbnails), então nenhuma entra enquanto esta espera.
void ObsEngine::finishPendingThumbnails()
{
    const bool busy = [this] {
        const QMutexLocker lock(&m_thumbnailMutex);
        return m_thumbnailBusy;
    }();
    if (busy)
        obs_queue_task(OBS_TASK_GRAPHICS, [](void *) {}, nullptr, true);
}

bool ObsEngine::initialize(const Options &options, QString *error)
{
    m_obs->runtime.setAudioSampleRate(options.audioSampleRate);
    if (!m_obs->runtime.start(ObsPlatform::installedPaths(), m_format, error))
        return false;
    createNdiRuntime(options.ndiLibraries);

    m_obs->masterBus = std::make_unique<ObsMasterBus>(m_obs->runtime.audioSampleRate());
    m_obs->encoders.setMasterAudio(m_obs->masterBus->audio());
    createSourceFactory();
    m_obs->alwaysOn = std::make_unique<ObsAlwaysOnAudio>(m_obs->scenes);
    m_obs->mediaResume = std::make_unique<ObsMediaResume>(m_obs->scenes);
    m_obs->scenes.setCallbacks(
        [this](InputId input, int index, int count) { emit sequencePositionChanged(input, index, count); },
        [this](const QString &message) { emit errorOccurred(message); });
    // Callbacks da libobs chegam em outras threads: tudo volta para a thread do Qt.
    createTransitions();
    m_obs->thumbnails = std::make_unique<ObsThumbnails>(QSize(m_format.width, m_format.height), screenPixelRatio());
    createAudio(options.audioSinks);
    createRecorder();

    m_obs->streamer = std::make_unique<ObsStreamer>(
        [this](bool active, const QString &failure) {
            QMetaObject::invokeMethod(
                this, [this, active, failure] { reportOutputState(&Engine::streamingStateChanged, active, failure); },
                Qt::QueuedConnection);
        },
        m_obs->masterBus->audio());

    createNdiOutputs();
    m_obs->iso = std::make_unique<ObsIsoRecorder>(m_obs->encoders, ObsIsoRecorder::reportingTo(this));
    m_obs->replay = std::make_unique<ObsReplayBuffer>(m_obs->encoders, ObsReplayBuffer::reportingTo(this));
    m_obs->video = std::make_unique<ObsVideoReset>(ObsVideoReset::Parts{
        m_obs->runtime, *m_obs->replay, m_obs->encoders,
        [this] { return m_obs->recorder->active() || m_obs->streamer->active() || m_obs->iso->active(); }});
    m_obs->loudness = std::make_unique<ObsLoudness>(
        [this](double momentary, double shortTerm) {
            QMetaObject::invokeMethod(
                this, [this, momentary, shortTerm] { emit programLoudness(momentary, shortTerm); },
                Qt::QueuedConnection);
        },
        m_obs->masterBus->audio());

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
    m_obs->shown.clear(); // solta as cenas antigas junto com o rebuild
    m_obs->alwaysOn->clear(); // os do preset anterior saem; os deste entram pelo modo de cada input
    m_obs->mediaResume->clear();
    {
        const ObsSourcesRebuild rebuild(m_obs->sourceHolders(), NoInput);
        m_obs->scenes.rebuild(project.inputs, *m_obs->factory, m_format);
    }
    for (const Input &input : project.inputs) {
        applyAudioMode(input.id, input.audio);
        m_obs->mediaResume->follow(input);
    }
    retargetDisplays(); // cenas novas: displays de um input deixam de mostrar a cena antiga
    refreshShown();
    applyNdiTally();
    const QStringList silent = m_obs->audio->load(project.audioChannels, project.audio);
    m_obs->masterBus->setSettings(project.audio);
    if (!silent.isEmpty())
        emit errorOccurred(tr("Sem dispositivo de áudio para: %1.").arg(silent.join(QStringLiteral(", "))));
    qCInfo(lcEngine) << "Projeto carregado na libobs:" << project.name << project.inputs.size() << "inputs";
    if (formatRefused)
        emit videoFormatChanged(m_format);
}

// Só a cor mudou: o vídeo é refeito (obs_reset_video), mas as fontes, enquadradas no mesmo
// quadro, continuam. O replay recomeça de qualquer jeito (ObsReplayBuffer::whileStopped).
void ObsEngine::setVideoFormat(const VideoFormat &format, const QList<Input> &inputs)
{
    const VideoFormat previous = m_format;
    if (!VideoFormats::same(format, m_format) && resetVideo(format)) {
        if (!VideoFormats::sameFrame(previous, m_format))
            rebuildSources(inputs);
        qCInfo(lcEngine) << "Formato de vídeo aplicado:" << m_format.label() << m_format.color.toMap();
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
    if (m_obs->streamer) // vale para a próxima transmissão: o encoder é criado ao começar
        m_obs->streamer->setScaleType(ObsScaleFilter::fromQuality(quality));
}

// Devolve se `format` ficou valendo. Na recusa (ObsVideoReset), o formato anterior continua e
// o motivo vai para o operador.
bool ObsEngine::resetVideo(const VideoFormat &format)
{
    if (VideoFormats::same(format, m_format))
        return true;
    cancelPerformanceTest(); // a saída do teste seguraria o vídeo (obs_reset_video recusaria)
    // obs_reset_video joga fora as tarefas da fila de vídeo: uma captura de miniatura descartada
    // deixaria as miniaturas paradas até reabrir e as fontes dela presas (câmera aberta).
    finishPendingThumbnails();
    QString error;
    // As saídas NDI seguram o vídeo (callbacks e views): soltam e voltam no formato que ficar
    // valendo, com o mesmo sender. Com uma trava ligada a troca nem começa: nada a soltar.
    if (!m_obs->video->locked())
        m_obs->ndi->suspend();
    const bool applied = m_obs->video->apply(format, &m_format, &error);
    m_obs->ndi->resume();
    if (!applied) {
        emit errorOccurred(error);
        return false;
    }
    m_obs->bus->setFormat(m_format);
    if (m_obs->thumbnails)
        m_obs->thumbnails->setCanvas({m_format.width, m_format.height});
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
    applyAudioMode(input.id, input.audio);
    m_obs->mediaResume->follow(input);
    retargetDisplays();
    refreshShown();
    applyNdiTally();
}

void ObsEngine::updateInput(const Input &input)
{
    {
        const ObsSourcesRebuild rebuild(m_obs->sourceHolders(), input.id); // solo e WAV voltam na fonte nova
        m_obs->scenes.update(ObsDeviceGate::filter(input), *m_obs->factory, m_format);
    }
    applyAudioMode(input.id, input.audio); // as propriedades podem ter trocado o modo
    m_obs->mediaResume->follow(input); // fonte nova: guarda o ponto de novo
    refreshShown(); // "Pausar fora do ar" pode ter mudado
    applyNdiTally(); // fonte nova: a luz volta a valer
}

void ObsEngine::removeInput(InputId input)
{
    // O controlador já tirou o input do ar; se for o preview, os displays param de desenhá-lo.
    if (input == m_preview)
        setPreviewSource(NoInput);
    m_obs->iso->dropInput(input); // o view do ISO seguraria a cena (e a câmera) do input
    m_obs->ndi->dropInput(input); // idem o view da saída NDI, que para
    m_obs->alwaysOn->forget(input);
    m_obs->mediaResume->forget(input);
    {
        const ObsSourcesRebuild rebuild(m_obs->sourceHolders(), input); // o solo de `input` fica mudo
        m_obs->scenes.remove(input);
    }
    retargetDisplays(); // solta a cena (e a câmera dela) que um display do input ainda segurava
    refreshShown();
}

QList<DeviceInfo> ObsEngine::devices(InputKind::Value kind) const
{
    return PlatformDevices::forKind(kind);
}

// A fábrica lê as resoluções de cada câmera da última leitura (ObsCameraScan): criar uma câmera
// (input novo, prévia do rascunho) não enumera o DirectShow na thread da interface.
void ObsEngine::createSourceFactory()
{
    m_obs->factory = std::make_unique<ObsSourceFactory>();
    m_obs->factory->setCameraResolutions([this](const QString &device) { return m_obs->cameras.resolutionsOf(device); });
}

void ObsEngine::scanCameras()
{
    m_obs->cameras.scan([this](const QList<DeviceInfo> &cameras) { emit camerasScanned(cameras); });
}

QStringList ObsEngine::cameraResolutions(const QString &device) const
{
    return m_obs->cameras.resolutionsOf(device);
}

void ObsEngine::setInputImage(InputId input, const ImageAdjust &image)
{
    m_obs->scenes.setImage(input, image);
}

void ObsEngine::setInputPlacement(InputId input, const Placement &placement)
{
    m_obs->scenes.setPlacement(input, placement, m_format);
}

void ObsEngine::setInputFrameFit(InputId input, FrameFit fit)
{
    m_obs->scenes.setFrameFit(input, fit, m_format);
}

void ObsEngine::setInputAudio(InputId input, const InputAudio &audio)
{
    m_obs->scenes.setAudio(input, audio);
    applyAudioMode(input, audio);
}

void ObsEngine::applyAudioMode(InputId input, const InputAudio &audio)
{
    m_obs->alwaysOn->setAlwaysOn(input, audio.mode == InputAudio::Mode::AlwaysOn);
    m_obs->mediaResume->reapply(input); // sair do "Sempre ligado" religa o recomeço na fonte
}

void ObsEngine::setInputMuted(InputId input, bool muted)
{
    m_obs->scenes.setMuted(input, muted);
}

void ObsEngine::setInputStreamAudio(InputId input, bool receive)
{
    const ObsSourcesRebuild rebuild(m_obs->sourceHolders(), input); // o solo escuta o stream só com o áudio ligado
    m_obs->scenes.setStreamAudio(input, receive);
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
    m_obs->ndi->retargetPreview();
    refreshShown();
    applyNdiTally();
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
    m_obs->iso->start(targets, encoding,
                      {[this](InputId input) { return m_obs->scenes.sceneSource(input); },
                       [this](InputId input) { return m_obs->scenes.mediaSource(input); }});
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

void ObsEngine::setThumbnailKeys(const QList<int> &keys)
{
    m_obs->thumbnails->setKeys(keys);
    // Program e preview no lugar do vídeo nativo andam a ~30 por segundo (ThumbnailRotation).
    m_thumbnailTimer.setInterval(ThumbnailRotation::intervalFor(keys));
    if (m_obs->thumbnails->isEmpty())
        m_thumbnailTimer.stop();
    else if (!m_thumbnailTimer.isActive())
        m_thumbnailTimer.start();
    refreshShown();
}

DisplayId ObsEngine::createDisplay(WId nativeView, QSize pixelSize, DisplayTarget target)
{
    const DisplayId display =
        m_obs->displays.create(nativeView, pixelSize, target, m_obs->scenes.sceneSource(target.input));
    refreshShown();
    return display;
}

void ObsEngine::resizeDisplay(DisplayId display, QSize pixelSize)
{
    m_obs->displays.resize(display, pixelSize);
}

void ObsEngine::destroyDisplay(DisplayId display)
{
    m_obs->displays.destroy(display);
    refreshShown();
}

void ObsEngine::setDisplayEnabled(DisplayId display, bool enabled)
{
    m_obs->displays.setEnabled(display, enabled);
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
    m_obs->masterBus->logProblems();
    m_obs->frameDrops.poll();
}

namespace {

struct ThumbnailCapture
{
    ObsEngine *engine = nullptr;
    ObsThumbnails *thumbnails = nullptr;
    QHash<int, obs_source_t *> sources; // referência extra, solta na thread de vídeo
    QList<int> due;
};

} // namespace

void ObsEngine::publishThumbnails()
{
    // Ocupado antes de isEmpty: isEmpty usa a trava dos slots, que a captura em andamento segura
    // na thread de vídeo, e a interface ficava esperando por ela. Só esta thread liga o ocupado.
    {
        const QMutexLocker lock(&m_thumbnailMutex);
        if (m_thumbnailBusy)
            return;
    }
    if (!m_obs->thumbnails || m_obs->thumbnails->isEmpty())
        return;
    {
        const QMutexLocker lock(&m_thumbnailMutex);
        m_thumbnailBusy = true;
    }

    auto *job = new ThumbnailCapture;
    job->engine = this;
    job->thumbnails = m_obs->thumbnails.get();
    job->due = m_obs->thumbnailRotation.next(m_obs->thumbnails->keys());
    for (int key : job->due) {
        if (key == ProgramThumbnailKey)
            continue;
        obs_source_t *source = key == DraftThumbnailKey ? m_obs->draft.source()
                                                        : m_obs->scenes.sceneSource(key == PreviewThumbnailKey ? m_preview : key);
        // Referência própria da tarefa (nula se a fonte já está saindo), solta na thread de vídeo.
        if (obs_source_t *held = source ? obs_source_get_ref(source) : nullptr)
            job->sources.insert(key, held);
    }
    obs_queue_task(OBS_TASK_GRAPHICS, &ObsEngine::captureThumbnails, job, false);
}

void ObsEngine::captureThumbnails(void *param)
{
    const std::unique_ptr<ThumbnailCapture> job(static_cast<ThumbnailCapture *>(param));
    const auto sourceFor = [&job](int key) { return job->sources.value(key, nullptr); };
    const QList<QPair<int, QImage>> frames = job->thumbnails->capture(sourceFor, job->due);
    for (obs_source_t *source : job->sources)
        obs_source_release(source);
    // Enfileira o aviso antes de soltar m_thumbnailBusy: o destrutor, se estiver esperando esta
    // tarefa, só segue depois dela, e o evento cai fora se o motor já estiver saindo.
    QMetaObject::invokeMethod(
        job->engine, [engine = job->engine, frames] {
            for (const auto &[key, image] : frames)
                emit engine->thumbnailReady(key, image);
        },
        Qt::QueuedConnection);
    const QMutexLocker lock(&job->engine->m_thumbnailMutex);
    job->engine->m_thumbnailBusy = false;
}

} // namespace fourclip
