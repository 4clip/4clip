#include "CloudUploadController.h"

#include "CloudClock.h"
#include "Logging.h"

#include <QFileInfo>

namespace take {

CloudUploadController::CloudUploadController(const Dependencies &dependencies, QObject *parent)
    : QObject(parent)
    , m_clock(dependencies.clock)
    , m_store(dependencies.settings, dependencies.secrets)
    , m_settings(m_store.load())
    , m_queue(UploadQueueStore(dependencies.queueFile), this)
    , m_gate(this)
    , m_limiter([clock = dependencies.clock] { return clock->monotonicMs(); })
    , m_s3(dependencies.network, dependencies.clock, dependencies.s3Options, this)
    , m_googleAccount({dependencies.secrets, dependencies.network, dependencies.clock, dependencies.googleApp,
          dependencies.google, dependencies.openBrowser}, this)
    , m_drive({dependencies.network, &m_googleAccount, dependencies.google, dependencies.driveOptions}, this)
    , m_driveFolders(dependencies.network, &m_googleAccount, dependencies.google, this)
    , m_dispatcher({&m_queue, &m_gate, dependencies.clock, &m_limiter}, this)
    , m_cleanup(&m_queue)
{
    m_dispatcher.addDestination(&m_s3);
    m_dispatcher.addDestination(&m_drive);
    connect(&m_dispatcher, &UploadDispatcher::uploaded, this, [this](const UploadJob &job) { emit uploaded(job.id); });
    connect(&m_dispatcher, &UploadDispatcher::failed, this, [this](const UploadJob &job) { emit uploadFailed(job.id); });
    m_queue.load();
    applySettings();
    scheduleCleanup();
}

void CloudUploadController::setSettings(const CloudSettings &settings)
{
    const QString secret = m_settings.s3.secretKey;
    m_settings = settings;
    m_settings.s3.secretKey = secret;
    m_store.save(m_settings);
    applySettings();
}

bool CloudUploadController::setS3Secret(const QString &secret)
{
    if (!m_store.saveS3Secret(secret))
        return false;
    m_settings.s3.secretKey = secret;
    applySettings();
    return true;
}

bool CloudUploadController::enqueue(const QString &filePath, UploadJob::Kind kind, const QString &presetName)
{
    const QFileInfo file(filePath);
    if (!m_settings.shouldUpload(kind) || !file.isFile())
        return false;
    UploadJob job = UploadJob::create(file.absoluteFilePath(), file.size(), kind, m_settings.destinationId);
    job.presetName = presetName;
    job.recordedAt = m_clock->now();
    if (!m_queue.add(job))
        return false;
    qCInfo(lcCloud) << "Na fila de envio:" << job.filePath;
    m_dispatcher.kick();
    return true;
}

void CloudUploadController::setStreaming(bool streaming)
{
    m_gate.setStreaming(streaming);
}

void CloudUploadController::retry(const QString &jobId)
{
    m_dispatcher.retry(jobId);
}

void CloudUploadController::remove(const QString &jobId)
{
    m_dispatcher.remove(jobId);
}

void CloudUploadController::testConnection()
{
    CloudDestination *destination = m_dispatcher.destination(m_settings.destinationId);
    if (!destination) {
        emit connectionTested(false, tr("Escolha um destino de nuvem."));
        return;
    }
    destination->testConnection([this](const CloudResult &result) {
        emit connectionTested(result.ok(), result.ok() ? tr("Conexão funcionando.") : result.error);
    });
}

int CloudUploadController::cleanUpLocalCopies()
{
    return m_cleanup.run(m_settings.deleteLocal, m_clock->now());
}

void CloudUploadController::applySettings()
{
    m_s3.setConfig(m_settings.s3);
    m_drive.setConfig(m_settings.drive);
    if (m_limiter.bytesPerSecond() != m_settings.bandwidthBytesPerSecond())
        m_limiter.setBytesPerSecond(m_settings.bandwidthBytesPerSecond());
    m_gate.setOnlyWhenNotStreaming(m_settings.onlyWhenNotStreaming);
    m_gate.setEnabled(m_settings.enabled);
    m_dispatcher.kick();
}

void CloudUploadController::scheduleCleanup()
{
    cleanUpLocalCopies();
    m_clock->schedule(CleanupIntervalMs, this, [this] { scheduleCleanup(); });
}

} // namespace take
