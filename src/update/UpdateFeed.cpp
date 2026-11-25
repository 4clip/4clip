#include "UpdateFeed.h"

#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>

#include <optional>

namespace fourclip {

namespace {

constexpr qsizetype Sha256Size = 32;
constexpr qsizetype MaxNameLength = 128;

bool isPlainFileName(const QString &name)
{
    return !name.isEmpty() && name.size() <= MaxNameLength && !name.contains(QLatin1Char('/'))
        && !name.contains(QLatin1Char('\\')) && !name.startsWith(QLatin1Char('.'));
}

std::optional<UpdatePackage> readPackage(const QJsonObject &object)
{
    UpdatePackage package;
    package.name = object.value(QLatin1String("name")).toString();
    package.url = QUrl(object.value(QLatin1String("url")).toString(), QUrl::StrictMode);
    package.size = object.value(QLatin1String("size")).toInteger(-1);
    package.sha256 = QByteArray::fromHex(object.value(QLatin1String("sha256")).toString().toLatin1());
    const bool valid = isPlainFileName(package.name) && UpdateFeed::isAllowedUrl(package.url) && package.size > 0
        && package.size <= UpdateFeed::MaxPackageSize && package.sha256.size() == Sha256Size;
    return valid ? std::optional(package) : std::nullopt;
}

bool readHeader(const QJsonObject &root, UpdateRelease &release)
{
    if (root.value(QLatin1String("format")).toInt() != UpdateFeed::Format
        || root.value(QLatin1String("channel")).toString() != QLatin1String("stable"))
        return false;
    release.version = QVersionNumber::fromString(root.value(QLatin1String("version")).toString());
    release.notes = root.value(QLatin1String("notes")).toString();
    release.publishedAt = QDateTime::fromString(root.value(QLatin1String("publishedAt")).toString(), Qt::ISODate);
    return !release.version.isNull() && release.notes.size() <= UpdateFeed::MaxNotesLength;
}

} // namespace

UpdateFeed::Result UpdateFeed::parse(const QByteArray &json, const QString &platform)
{
    Result result;
    if (json.size() > MaxSize)
        return result;
    const QJsonObject root = QJsonDocument::fromJson(json).object();
    if (!readHeader(root, result.release))
        return result;
    const QJsonObject packages = root.value(QLatin1String("packages")).toObject();
    if (!packages.contains(platform)) {
        result.status = Status::NoPackage;
        return result;
    }
    const std::optional<UpdatePackage> package = readPackage(packages.value(platform).toObject());
    if (!package)
        return result;
    result.release.package = *package;
    result.status = Status::Ok;
    return result;
}

bool UpdateFeed::isAllowedUrl(const QUrl &url)
{
    if (!url.isValid() || url.host().isEmpty())
        return false;
    if (url.scheme() == QLatin1String("https"))
        return true;
    const QString host = url.host();
    return url.scheme() == QLatin1String("http")
        && (host == QLatin1String("localhost") || QHostAddress(host).isLoopback());
}

} // namespace fourclip
