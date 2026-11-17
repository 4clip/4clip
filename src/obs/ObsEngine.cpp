#include "ObsEngine.h"

#include "Logging.h"
#include "ObsDisplays.h"
#include "ObsInputScenes.h"
#include "ObsProgramBus.h"
#include "ObsRecorder.h"
#include "ObsRuntime.h"
#include "ObsSourceFactory.h"

#include <QDateTime>
#include <QDir>
#include <QStandardPaths>

#include <util/platform.h>

namespace take {

namespace {

constexpr int ProgressIntervalMs = 16;
constexpr int StatsIntervalMs = 1000;
constexpr double UnknownGpu = -1.0;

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
    std::unique_ptr<ObsRecorder> recorder;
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
}

ObsEngine::~ObsEngine()
{
    // Para os timers antes de soltar as peças que eles consultam.
    m_progressTimer.stop();
    m_statsTimer.stop();
}

bool ObsEngine::initialize(QString *error)
{
    if (!m_obs->runtime.start(ObsRuntime::Paths::fromBundle(), m_format, error))
        return false;

    m_obs->factory = std::make_unique<ObsSourceFactory>();
    // Callbacks da libobs chegam em outras threads: tudo volta para a thread do Qt.
    m_obs->bus = std::make_unique<ObsProgramBus>(*m_obs->factory, m_format, [this] {
        QMetaObject::invokeMethod(this, &ObsEngine::finishTransition, Qt::QueuedConnection);
    });
    m_obs->recorder = std::make_unique<ObsRecorder>([this](bool active, const QString &failure) {
        QMetaObject::invokeMethod(
            this, [this, active, failure] { reportRecordingState(active, failure); }, Qt::QueuedConnection);
    });

    m_obs->cpuUsage = os_cpu_usage_info_start();
    m_statsTimer.start();
    return true;
}

QString ObsEngine::name() const
{
    return QStringLiteral("libobs");
}

void ObsEngine::loadProject(const Project &project)
{
    m_projectName = project.name;
    if (project.format.width != m_format.width || project.format.height != m_format.height
        || !qFuzzyCompare(project.format.fps, m_format.fps)) {
        QString error;
        if (m_obs->runtime.resetVideo(project.format, &error))
            m_format = project.format;
        else
            emit errorOccurred(error);
    }
    m_obs->scenes.rebuild(project.inputs, *m_obs->factory, m_format);
    qCInfo(lcEngine) << "Projeto carregado na libobs:" << project.name << project.inputs.size() << "inputs";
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
    m_obs->bus->setFadeToBlack(on);
}

void ObsEngine::setRecording(bool on)
{
    if (!on) {
        m_obs->recorder->stop();
        return;
    }
    QString error;
    if (!m_obs->recorder->start(recordingPath(), &error)) {
        emit errorOccurred(error);
        emit recordingStateChanged(false);
    }
}

void ObsEngine::setStreaming(bool on)
{
    if (on)
        emit errorOccurred(tr("A transmissão ainda não está disponível: os destinos e chaves entram na etapa 4."));
    emit streamingStateChanged(false);
}

void ObsEngine::setAudioVolume(int channel, double db)
{
    // Etapa 3: canais do mixer ligados às fontes de áudio dos inputs.
    Q_UNUSED(channel)
    Q_UNUSED(db)
}

void ObsEngine::setAudioMuted(int channel, bool muted)
{
    // Etapa 3: idem setAudioVolume.
    Q_UNUSED(channel)
    Q_UNUSED(muted)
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

void ObsEngine::finishTransition()
{
    m_progressTimer.stop();
    emit transitionProgress(1.0);
    emit transitionFinished();
}

void ObsEngine::reportRecordingState(bool active, const QString &error)
{
    if (!error.isEmpty())
        emit errorOccurred(error);
    emit recordingStateChanged(active);
}

void ObsEngine::publishStats()
{
    const double fps = obs_get_active_fps();
    const double renderMs = static_cast<double>(obs_get_average_frame_time_ns()) / 1'000'000.0;
    const double cpu = m_obs->cpuUsage ? os_cpu_usage_info_query(m_obs->cpuUsage) : 0.0;
    emit statsUpdated(fps, renderMs, cpu, UnknownGpu);
}

QString ObsEngine::recordingPath() const
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation) + QStringLiteral("/Take");
    QDir().mkpath(folder);
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH-mm-ss"));
    return QStringLiteral("%1/%2 %3.mp4").arg(folder, m_projectName, stamp);
}

} // namespace take
