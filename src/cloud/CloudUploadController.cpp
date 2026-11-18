#include "CloudUploadController.h"

#include "CloudClock.h"
#include "GoogleAccountController.h"
#include "Logging.h"
#include "UploadQueueModel.h"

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
    connect(&m_dispatcher, &UploadDispatcher::uploaded, this, &CloudUploadController::onUploaded);
    connect(&m_dispatcher, &UploadDispatcher::failed, this, &CloudUploadController::onFailed);
    connect(&m_gate, &UploadGate::changed, this, &CloudUploadController::statusChanged);
    connect(&m_googleAccount, &DriveAuth::connectedChanged, this, &CloudUploadController::statusChanged);
    m_queue.load(); // o que ficou da última vez continua (respeitando o portão)
    m_uploads = new UploadQueueModel(&m_queue, this);
    m_google = new GoogleAccountController(&m_googleAccount, &m_driveFolders, this);
    connect(m_google, &GoogleAccountController::folderCreated, this, &CloudUploadController::chooseDriveFolder);
    applySettings();
    scheduleCleanup();
}

void CloudUploadController::setSettings(const CloudSettings &settings)
{
    const QString secret = m_settings.s3.secretKey;
    const QVariantMap before = m_settings.toMap();
    m_settings = settings;
    m_settings.s3.secretKey = secret;
    m_store.save(m_settings);
    applySettings();
    if (m_settings.toMap() != before) {
        emit settingsChanged();
        emit statusChanged();
    }
}

bool CloudUploadController::setS3Secret(const QString &secret)
{
    if (secret == m_settings.s3.secretKey)
        return true;
    if (!m_store.saveS3Secret(secret))
        return false;
    m_settings.s3.secretKey = secret;
    applySettings();
    emit settingsChanged();
    emit statusChanged();
    return true;
}

bool CloudUploadController::enqueue(const QString &filePath, UploadJob::Kind kind, const QString &presetName)
{
    return enqueue(UploadRequest {filePath, kind, presetName, {}});
}

bool CloudUploadController::enqueue(const UploadRequest &request)
{
    const QFileInfo file(request.filePath);
    const QString destination = resolveDestination(request.destinationId);
    if (!m_settings.shouldUpload(request.kind) || destination.isEmpty() || !file.isFile())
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

// O destino pedido pelo preset (vazio = o deste computador), se está pronto para enviar.
QString CloudUploadController::resolveDestination(const QString &requested) const
{
    const QString id = CloudSettings::isDestination(requested) ? requested : m_settings.destinationId;
    if (requested == CloudSettings::noneId())
        return {};
    const QString problem = destinationProblem(id);
    if (!problem.isEmpty()) {
        qCInfo(lcCloud).noquote() << "Destino" << id << "não está pronto:" << problem;
        return {};
    }
    return id;
}

QString CloudUploadController::destinationProblem(const QString &id) const
{
    if (id == CloudSettings::s3Id())
        return m_settings.s3.problem();
    if (id == CloudSettings::driveId()) {
        const QString account = m_googleAccount.problem();
        return account.isEmpty() ? m_settings.drive.problem() : account;
    }
    return tr("Escolha um destino de nuvem.");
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

void CloudUploadController::update(const QVariantMap &fields)
{
    setSettings(m_settings.withFields(fields));
}

bool CloudUploadController::saveS3Secret(const QString &secret)
{
    return setS3Secret(secret);
}

void CloudUploadController::chooseDriveFolder(const QString &id, const QString &name)
{
    if (id.isEmpty())
        return;
    CloudSettings settings = m_settings;
    settings.drive = {id, name};
    settings.destinationId = CloudSettings::driveId();
    setSettings(settings);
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
    if (m_testing)
        return;
    if (!destination) {
        emit connectionTested(false, tr("Escolha um destino de nuvem."));
        return;
    }
    setTesting(true);
    destination->testConnection([this](const CloudResult &result) {
        setTesting(false);
        emit connectionTested(result.ok(), result.ok() ? tr("Conexão funcionando.") : result.error);
    });
}

void CloudUploadController::retranslate()
{
    emit statusChanged(); // destinationProblem
    m_google->retranslate();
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

void CloudUploadController::setTesting(bool testing)
{
    if (testing == m_testing)
        return;
    m_testing = testing;
    emit testingChanged();
}

void CloudUploadController::onUploaded(const UploadJob &job)
{
    emit notice(tr("Gravação enviada para a nuvem: %1").arg(job.fileName()));
    emit uploaded(job.id);
}

void CloudUploadController::onFailed(const UploadJob &job)
{
    emit notice(tr("Não foi possível enviar %1 para a nuvem: %2").arg(job.fileName(), job.error));
    emit uploadFailed(job.id);
}

} // namespace take
