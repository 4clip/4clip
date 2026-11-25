#include "CloudSettingsController.h"

#include "CloudClock.h"
#include "GoogleAccountController.h"
#include "Logging.h"

namespace fourclip {

namespace {

const QStringList DestinationIds {CloudSettings::s3Id(), CloudSettings::driveId()};

// O que define para onde e como a gravação vai (o resto das opções não muda o teste).
bool sameDestination(const CloudSettings &a, const CloudSettings &b)
{
    return a.destinationId == b.destinationId && a.s3 == b.s3 && a.drive == b.drive;
}

} // namespace

CloudSettingsController::CloudSettingsController(const Dependencies &dependencies, QObject *parent)
    : QObject(parent)
    , m_store(dependencies.settings, dependencies.secrets)
    , m_settings(m_store.load())
    , m_limiter([clock = dependencies.clock] { return clock->monotonicMs(); })
    , m_s3({dependencies.network, dependencies.clock, &m_limiter, dependencies.s3Options}, this)
    , m_googleAccount({dependencies.secrets, dependencies.network, dependencies.clock, dependencies.googleApp,
          dependencies.google, dependencies.openBrowser}, this)
    , m_drive({dependencies.network, &m_googleAccount, dependencies.google, dependencies.clock, &m_limiter,
          dependencies.driveOptions}, this)
    , m_driveFolders(dependencies.network, &m_googleAccount, dependencies.google, this)
{
    m_google = new GoogleAccountController(&m_googleAccount, &m_driveFolders, this);
    connect(m_google, &GoogleAccountController::folderCreated, this, &CloudSettingsController::chooseDriveFolder);
    connect(&m_googleAccount, &DriveAuth::connectedChanged, this, &CloudSettingsController::refreshProblems);
    applySettings();
    m_problems = problems();
}

void CloudSettingsController::setSettings(const CloudSettings &settings)
{
    const CloudSettings before = m_settings;
    m_settings = settings;
    m_settings.s3.secretKey = before.s3.secretKey;
    m_store.save(m_settings);
    applySettings();
    if (m_settings.toMap() != before.toMap())
        emit settingsChanged();
    if (!sameDestination(m_settings, before))
        emit destinationChanged();
    refreshProblems();
}

bool CloudSettingsController::saveS3Secret(const QString &secret)
{
    if (secret == m_settings.s3.secretKey)
        return true;
    if (!m_store.saveS3Secret(secret))
        return false;
    const bool had = hasS3Secret();
    m_settings.s3.secretKey = secret;
    applySettings();
    if (had != hasS3Secret())
        emit secretChanged();
    emit destinationChanged();
    refreshProblems();
    return true;
}

QVariantMap CloudSettingsController::destinationProblems() const
{
    QVariantMap map;
    for (qsizetype i = 0; i < DestinationIds.size(); ++i)
        map.insert(DestinationIds.at(i), m_problems.value(i).text());
    return map;
}

QList<CloudDestination *> CloudSettingsController::destinations()
{
    return {&m_s3, &m_drive};
}

QString CloudSettingsController::readyDestination(const QString &requested) const
{
    if (requested == CloudSettings::noneId())
        return {};
    const QString id = CloudSettings::isDestination(requested) ? requested : m_settings.destinationId;
    const CloudMessage problem = problemOf(id);
    if (!problem.isEmpty()) {
        qCInfo(lcCloud).noquote() << "Destino" << id << "não está pronto:" << problem.text();
        return {};
    }
    return id;
}

CloudMessage CloudSettingsController::problemOf(const QString &id) const
{
    if (id == CloudSettings::s3Id())
        return m_settings.s3.problem();
    if (id == CloudSettings::driveId()) {
        const CloudMessage account = m_googleAccount.problem();
        return account.isEmpty() ? m_settings.drive.problem() : account;
    }
    return CloudMessage::of("CloudSettingsController", QT_TRANSLATE_NOOP("CloudSettingsController", "Escolha um destino de nuvem."));
}

QList<CloudMessage> CloudSettingsController::problems() const
{
    QList<CloudMessage> list;
    for (const QString &id : DestinationIds)
        list.append(problemOf(id));
    return list;
}

void CloudSettingsController::refreshProblems()
{
    const QList<CloudMessage> now = problems();
    if (now == m_problems)
        return;
    m_problems = now;
    emit destinationProblemsChanged();
}

void CloudSettingsController::retranslate()
{
    emit destinationProblemsChanged();
    m_google->retranslate();
}

void CloudSettingsController::update(const QVariantMap &fields)
{
    setSettings(m_settings.withFields(fields));
}

void CloudSettingsController::chooseDriveFolder(const QString &id, const QString &name)
{
    if (id.isEmpty())
        return;
    CloudSettings settings = m_settings;
    settings.drive = {id, name};
    settings.destinationId = CloudSettings::driveId();
    setSettings(settings);
}

void CloudSettingsController::testConnection()
{
    if (m_testing)
        return;
    CloudDestination *destination = m_settings.destinationId == CloudSettings::driveId()
        ? static_cast<CloudDestination *>(&m_drive) : &m_s3;
    setTesting(true);
    destination->testConnection([this](const CloudResult &result) {
        setTesting(false);
        emit connectionTested(result.ok(), result.ok() ? tr("Conexão funcionando.") : result.error.text());
    });
}

void CloudSettingsController::applySettings()
{
    m_s3.setConfig(m_settings.s3);
    m_drive.setConfig(m_settings.drive);
    if (m_limiter.bytesPerSecond() != m_settings.bandwidthBytesPerSecond())
        m_limiter.setBytesPerSecond(m_settings.bandwidthBytesPerSecond());
}

void CloudSettingsController::setTesting(bool testing)
{
    if (testing == m_testing)
        return;
    m_testing = testing;
    emit testingChanged();
}

} // namespace fourclip
