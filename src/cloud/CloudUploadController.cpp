#include "CloudUploadController.h"

#include "CloudClock.h"
#include "CloudSettingsController.h"
#include "Logging.h"
#include "UploadQueueModel.h"

#include <QFileInfo>

namespace fourclip {

CloudUploadController::CloudUploadController(const Dependencies &dependencies, QObject *parent)
    : QObject(parent)
    , m_settings(dependencies.settings)
    , m_clock(dependencies.clock)
    , m_queue(UploadQueueStore(dependencies.queueFile), this)
    , m_gate(this)
    , m_dispatcher({&m_queue, &m_gate, dependencies.clock,
                    [settings = dependencies.settings](const QString &id) { return settings->isDestinationReady(id); }},
                   this)
    , m_cleanup(&m_queue)
{
    for (CloudDestination *destination : m_settings->destinations())
        m_dispatcher.addDestination(destination);
    connect(&m_dispatcher, &UploadDispatcher::uploaded, this, &CloudUploadController::onUploaded);
    connect(&m_dispatcher, &UploadDispatcher::failed, this, &CloudUploadController::onFailed);
    connect(&m_gate, &UploadGate::changed, this, &CloudUploadController::statusChanged);
    // Opções, destino ou conta que mudam podem deixar a fila andar.
    connect(m_settings, &CloudSettingsController::settingsChanged, this, &CloudUploadController::applySettings);
    connect(m_settings, &CloudSettingsController::destinationChanged, this, &CloudUploadController::applySettings);
    connect(m_settings, &CloudSettingsController::destinationProblemsChanged, this,
        &CloudUploadController::applySettings);
    m_queue.load(); // o que ficou da última vez continua (respeitando o portão)
    m_uploads = new UploadQueueModel(&m_queue, this);
    applySettings();
    scheduleCleanup();
}

bool CloudUploadController::enqueue(const UploadRequest &request)
{
    const CloudSettings &settings = m_settings->settings();
    const QFileInfo file(request.filePath);
    if (!settings.shouldUpload(request.kind) || !file.isFile())
        return false;
    const QString destination = m_settings->readyDestination(request.destinationId);
    if (destination.isEmpty())
        return false;
    UploadJob job = UploadJob::create(file.absoluteFilePath(), file.size(), request.kind, destination);
    job.presetName = request.presetName;
    job.recordedAt = m_clock->now();
    if (!m_queue.add(job))
        return false;
    qCInfo(lcCloud) << "Na fila de envio:" << job.filePath << "→" << destination;
    m_dispatcher.kick();
    return true;
}

void CloudUploadController::setStreaming(bool streaming)
{
    m_gate.setStreaming(streaming);
}

QString CloudUploadController::status() const
{
    switch (m_gate.reason()) {
    case UploadGate::Reason::None: return QStringLiteral("ready");
    case UploadGate::Reason::Disabled: return QStringLiteral("disabled");
    case UploadGate::Reason::Streaming: return QStringLiteral("streaming");
    case UploadGate::Reason::Paused: return QStringLiteral("paused");
    }
    return {};
}

void CloudUploadController::retry(const QString &jobId)
{
    m_dispatcher.retry(jobId);
}

void CloudUploadController::remove(const QString &jobId)
{
    m_dispatcher.remove(jobId);
}

void CloudUploadController::pause()
{
    setPaused(true);
}

void CloudUploadController::resume()
{
    setPaused(false);
}

void CloudUploadController::setPaused(bool paused)
{
    if (paused == m_gate.isPaused())
        return;
    m_gate.setPaused(paused);
    emit pausedChanged();
}

int CloudUploadController::cleanUpLocalCopies()
{
    return m_cleanup.run(m_settings->settings().deleteLocal, m_clock->now());
}

void CloudUploadController::retranslate()
{
    m_uploads->retranslate();
}

void CloudUploadController::applySettings()
{
    const CloudSettings &settings = m_settings->settings();
    m_gate.setOnlyWhenNotStreaming(settings.onlyWhenNotStreaming);
    m_gate.setEnabled(settings.enabled);
    m_dispatcher.kick();
}

void CloudUploadController::scheduleCleanup()
{
    cleanUpLocalCopies();
    m_clock->schedule(CleanupIntervalMs, this, [this] { scheduleCleanup(); });
}

void CloudUploadController::onUploaded(const UploadJob &job)
{
    emit notice(tr("Gravação enviada para a nuvem: %1").arg(job.fileName()));
    emit uploaded(job);
}

void CloudUploadController::onFailed(const UploadJob &job)
{
    emit notice(tr("Não foi possível enviar %1 para a nuvem: %2").arg(job.fileName(), job.error.text()));
    emit uploadFailed(job);
}

} // namespace fourclip
