#include "CloudSettings.h"

#include "SecretStore.h"

#include <QSettings>

#include <algorithm>

namespace take {

namespace {

const QString EnabledKey = QStringLiteral("cloud/enabled");
const QString DestinationKey = QStringLiteral("cloud/destination");
const QString IsoKey = QStringLiteral("cloud/uploadIso");
const QString ReplayKey = QStringLiteral("cloud/uploadReplay");
const QString OnlyWhenNotStreamingKey = QStringLiteral("cloud/onlyWhenNotStreaming");
const QString BandwidthKey = QStringLiteral("cloud/bandwidthKbps");
const QString DeleteLocalKey = QStringLiteral("cloud/deleteLocal");
const QString DeleteLocalDaysKey = QStringLiteral("cloud/deleteLocalDays");
const QString S3Key = QStringLiteral("cloud/s3");
const QString DriveKey = QStringLiteral("cloud/drive");

} // namespace

bool CloudSettings::shouldUpload(UploadJob::Kind kind) const
{
    if (!enabled)
        return false;
    switch (kind) {
    case UploadJob::Kind::Program: return true;
    case UploadJob::Kind::Iso: return uploadIso;
    case UploadJob::Kind::Replay: return uploadReplay;
    }
    return false;
}

CloudSettingsStore::CloudSettingsStore(QSettings *settings, SecretStore *secrets)
    : m_settings(settings)
    , m_secrets(secrets)
{ }

CloudSettings CloudSettingsStore::load() const
{
    CloudSettings cloud;
    cloud.enabled = m_settings->value(EnabledKey, cloud.enabled).toBool();
    cloud.destinationId = m_settings->value(DestinationKey, cloud.destinationId).toString();
    cloud.uploadIso = m_settings->value(IsoKey, cloud.uploadIso).toBool();
    cloud.uploadReplay = m_settings->value(ReplayKey, cloud.uploadReplay).toBool();
    cloud.onlyWhenNotStreaming = m_settings->value(OnlyWhenNotStreamingKey, cloud.onlyWhenNotStreaming).toBool();
    cloud.bandwidthKbps = std::max(0, m_settings->value(BandwidthKey, 0).toInt());
    cloud.deleteLocal.enabled = m_settings->value(DeleteLocalKey, false).toBool();
    cloud.deleteLocal.days = std::max(1, m_settings->value(DeleteLocalDaysKey, CloudSettings::DefaultDeleteLocalDays).toInt());
    cloud.s3 = S3Config::fromMap(m_settings->value(S3Key).toMap());
    cloud.s3.secretKey = m_secrets->read(s3SecretKey());
    cloud.drive = DriveConfig::fromMap(m_settings->value(DriveKey).toMap());
    return cloud;
}

void CloudSettingsStore::save(const CloudSettings &cloud)
{
    m_settings->setValue(EnabledKey, cloud.enabled);
    m_settings->setValue(DestinationKey, cloud.destinationId);
    m_settings->setValue(IsoKey, cloud.uploadIso);
    m_settings->setValue(ReplayKey, cloud.uploadReplay);
    m_settings->setValue(OnlyWhenNotStreamingKey, cloud.onlyWhenNotStreaming);
    m_settings->setValue(BandwidthKey, std::max(0, cloud.bandwidthKbps));
    m_settings->setValue(DeleteLocalKey, cloud.deleteLocal.enabled);
    m_settings->setValue(DeleteLocalDaysKey, std::max(1, cloud.deleteLocal.days));
    m_settings->setValue(S3Key, cloud.s3.toMap());
    m_settings->setValue(DriveKey, cloud.drive.toMap());
}

bool CloudSettingsStore::saveS3Secret(const QString &secret)
{
    if (secret.isEmpty()) {
        m_secrets->remove(s3SecretKey());
        return true;
    }
    return m_secrets->write(s3SecretKey(), secret);
}

} // namespace take
