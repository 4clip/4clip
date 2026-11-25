#include "CloudSettings.h"

#include "SecretStore.h"

#include <QSettings>

#include <algorithm>

namespace fourclip {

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

// Chaves da tela (CloudSettings::toMap).
const QString MapEnabled = QStringLiteral("enabled");
const QString MapDestination = QStringLiteral("destination");
const QString MapIso = QStringLiteral("uploadIso");
const QString MapReplay = QStringLiteral("uploadReplay");
const QString MapOnlyWhenNotStreaming = QStringLiteral("onlyWhenNotStreaming");
const QString MapBandwidth = QStringLiteral("bandwidthKbps");
const QString MapDeleteLocal = QStringLiteral("deleteLocal");
const QString MapDeleteLocalDays = QStringLiteral("deleteLocalDays");
const QString MapS3 = QStringLiteral("s3");
const QString MapDrive = QStringLiteral("drive");

QVariantMap merged(QVariantMap base, const QVariantMap &fields)
{
    for (auto it = fields.cbegin(); it != fields.cend(); ++it)
        base.insert(it.key(), it.value());
    return base;
}

} // namespace

QVariantMap CloudSettings::toMap() const
{
    return {
        {MapEnabled, enabled},
        {MapDestination, destinationId},
        {MapIso, uploadIso},
        {MapReplay, uploadReplay},
        {MapOnlyWhenNotStreaming, onlyWhenNotStreaming},
        {MapBandwidth, bandwidthKbps},
        {MapDeleteLocal, deleteLocal.enabled},
        {MapDeleteLocalDays, deleteLocal.days},
        {MapS3, s3.toMap()},
        {MapDrive, drive.toMap()},
    };
}

CloudSettings CloudSettings::withFields(const QVariantMap &fields) const
{
    const QVariantMap map = merged(toMap(), fields);
    CloudSettings result = *this;
    result.enabled = map.value(MapEnabled).toBool();
    const QString destination = map.value(MapDestination).toString();
    if (isDestination(destination))
        result.destinationId = destination;
    result.uploadIso = map.value(MapIso).toBool();
    result.uploadReplay = map.value(MapReplay).toBool();
    result.onlyWhenNotStreaming = map.value(MapOnlyWhenNotStreaming).toBool();
    result.bandwidthKbps = std::clamp(map.value(MapBandwidth).toInt(), 0, MaxBandwidthKbps);
    result.deleteLocal = {map.value(MapDeleteLocal).toBool(), std::max(1, map.value(MapDeleteLocalDays).toInt())};
    result.s3 = S3Config::fromMap(merged(s3.toMap(), fields.value(MapS3).toMap()));
    result.s3.secretKey = s3.secretKey;
    result.drive = DriveConfig::fromMap(merged(drive.toMap(), fields.value(MapDrive).toMap()));
    return result;
}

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

} // namespace fourclip
