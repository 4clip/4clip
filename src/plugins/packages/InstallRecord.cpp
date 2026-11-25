#include "InstallRecord.h"

#include "PackageDigest.h"
#include "PackageNames.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace fourclip::plugin::packages {

namespace {

constexpr qint64 MaxRecordSize = 1024 * 1024;

std::optional<InstallRecord::Version> versionFrom(const QJsonObject &object)
{
    InstallRecord::Version version;
    version.isSigned = object.value(QLatin1String("signed")).toBool();
    version.keyId = object.value(QLatin1String("keyId")).toString();
    version.digest = QByteArray::fromHex(object.value(QLatin1String("digest")).toString().toLatin1());
    version.installedAt = QDateTime::fromString(object.value(QLatin1String("installedAt")).toString(), Qt::ISODate);
    if (version.digest.size() != PackageDigest::Size)
        return std::nullopt;
    return version;
}

QJsonObject toJson(const InstallRecord::Version &version)
{
    return {{QStringLiteral("signed"), version.isSigned},
            {QStringLiteral("keyId"), version.keyId},
            {QStringLiteral("digest"), QString::fromLatin1(version.digest.toHex())},
            {QStringLiteral("installedAt"), version.installedAt.toUTC().toString(Qt::ISODate)}};
}

QByteArray readSmallFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > MaxRecordSize)
        return {};
    return file.readAll();
}

} // namespace

std::optional<InstallRecord> InstallRecord::load(const QString &pluginDirectory)
{
    const QJsonObject root = QJsonDocument::fromJson(readSmallFile(QDir(pluginDirectory).filePath(FileName))).object();
    const QJsonObject versions = root.value(QLatin1String("versions")).toObject();
    InstallRecord record;
    record.active = root.value(QLatin1String("active")).toString();
    for (auto it = versions.constBegin(); it != versions.constEnd(); ++it) {
        const std::optional<Version> version = versionFrom(it.value().toObject());
        if (!PackageNames::isValidVersion(it.key()) || !version)
            return std::nullopt;
        record.versions.insert(it.key(), *version);
    }
    if (record.versions.isEmpty() || !record.versions.contains(record.active))
        return std::nullopt;
    return record;
}

bool InstallRecord::save(const QString &pluginDirectory) const
{
    QJsonObject versionsJson;
    for (auto it = versions.constBegin(); it != versions.constEnd(); ++it)
        versionsJson.insert(it.key(), toJson(it.value()));
    const QJsonObject root {{QStringLiteral("active"), active}, {QStringLiteral("versions"), versionsJson}};
    QSaveFile file(QDir(pluginDirectory).filePath(FileName));
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return file.commit();
}

} // namespace fourclip::plugin::packages
