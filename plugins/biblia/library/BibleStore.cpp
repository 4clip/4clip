#include "BibleStore.h"

#include "BibleLogging.h"

#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QSaveFile>

#include <algorithm>

namespace fourclip::biblia {

namespace {

const QLatin1String CatalogName("catalog.json"), InstalledName("installed.json");
const QLatin1String VersionsKey("versions"), FetchedAtKey("fetchedAt");
const QLatin1String Sha256Key("sha256"), BytesKey("bytes"), InstalledAtKey("installedAt");

QJsonObject toJson(const VersionInfo &info)
{
    return {
        {QStringLiteral("id"), info.id},
        {QStringLiteral("name"), info.name},
        {QStringLiteral("abbreviation"), info.abbreviation},
        {QStringLiteral("language"), info.language},
        {QStringLiteral("revision"), info.revision},
        {QStringLiteral("partial"), info.partial},
        {QStringLiteral("checksum"), info.checksum},
    };
}

VersionInfo versionFromJson(const QJsonObject &object)
{
    VersionInfo info;
    info.id = object.value(QLatin1String("id")).toString();
    info.name = object.value(QLatin1String("name")).toString();
    info.abbreviation = object.value(QLatin1String("abbreviation")).toString();
    info.language = object.value(QLatin1String("language")).toString();
    info.revision = object.value(QLatin1String("revision")).toString();
    info.partial = object.value(QLatin1String("partial")).toBool();
    info.checksum = object.value(QLatin1String("checksum")).toString();
    return info;
}

QJsonObject toJson(const InstalledVersion &version)
{
    QJsonObject object = toJson(version.info);
    object.insert(Sha256Key, version.sha256);
    object.insert(BytesKey, double(version.bytes));
    object.insert(InstalledAtKey, version.installedAt.toString(Qt::ISODateWithMs));
    return object;
}

InstalledVersion installedFromJson(const QJsonObject &object)
{
    InstalledVersion version;
    version.info = versionFromJson(object);
    version.sha256 = object.value(Sha256Key).toString();
    version.bytes = qint64(object.value(BytesKey).toDouble());
    version.installedAt = QDateTime::fromString(object.value(InstalledAtKey).toString(), Qt::ISODateWithMs);
    return version;
}

QJsonArray versionsArrayOf(const plugincommon::JsonFile &file)
{
    return file.read().value_or(QJsonObject()).value(VersionsKey).toArray();
}

QString sha256Of(const QByteArray &bytes)
{
    return QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
}

std::optional<QByteArray> readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return std::nullopt;
    return file.readAll();
}

bool writeFile(const QString &path, const QByteArray &bytes)
{
    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
        return false;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()) {
        qCWarning(lcBiblia) << "não foi possível gravar" << path << file.errorString();
        return false;
    }
    return file.commit();
}

// A lista com `entry` no lugar da versão de mesmo id (ou no fim, se é nova).
QList<InstalledVersion> withEntry(QList<InstalledVersion> versions, const InstalledVersion &entry)
{
    const auto existing = std::find_if(versions.begin(), versions.end(),
        [&entry](const InstalledVersion &version) { return version.info.id == entry.info.id; });
    if (existing != versions.end())
        *existing = entry;
    else
        versions.append(entry);
    return versions;
}

// Volta o arquivo do pacote ao que era antes de uma instalação que não terminou.
void restoreFile(const QString &path, const std::optional<QByteArray> &previous)
{
    if (previous)
        writeFile(path, *previous);
    else
        QFile::remove(path);
}

} // namespace

BibleStore::BibleStore(QString rootDir)
    : m_root(std::move(rootDir))
{
}

QList<VersionInfo> BibleStore::catalog() const
{
    QList<VersionInfo> versions;
    for (const QJsonValue &item : versionsArrayOf(catalogFile()))
        versions.append(versionFromJson(item.toObject()));
    return versions;
}

bool BibleStore::saveCatalog(const QList<VersionInfo> &versions)
{
    QJsonArray items;
    for (const VersionInfo &info : versions)
        items.append(toJson(info));
    const QString fetchedAt = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    if (!catalogFile().write({{VersionsKey, items}, {FetchedAtKey, fetchedAt}}))
        return false;
    ++m_revision;
    return true;
}

QList<InstalledVersion> BibleStore::installed() const
{
    QList<InstalledVersion> versions = indexEntries();
    versions.removeIf([this](const InstalledVersion &version) { return !hasPackageFile(version); });
    return versions;
}

QList<InstalledVersion> BibleStore::indexEntries() const
{
    QList<InstalledVersion> versions;
    for (const QJsonValue &item : versionsArrayOf(installedFile()))
        versions.append(installedFromJson(item.toObject()));
    return versions;
}

std::optional<InstalledVersion> BibleStore::installedVersion(const QString &id) const
{
    for (const InstalledVersion &version : installed()) {
        if (version.info.id == id)
            return version;
    }
    return std::nullopt;
}

QString BibleStore::packagePath(const QString &id) const
{
    return QDir(m_root).filePath(QStringLiteral("packages/%1.json").arg(id));
}

std::optional<QByteArray> BibleStore::packageBytes(const QString &id) const
{
    const std::optional<InstalledVersion> version = installedVersion(id);
    if (!version)
        return std::nullopt;
    return readVerified(packagePath(id), version->sha256);
}

std::optional<QByteArray> BibleStore::readVerified(const QString &path, const QString &sha256)
{
    std::optional<QByteArray> bytes = readFile(path);
    if (!bytes)
        return std::nullopt;
    if (sha256.isEmpty() || sha256Of(*bytes) != sha256) {
        qCWarning(lcBiblia) << "pacote alterado no disco, ignorado:" << path;
        return std::nullopt;
    }
    return bytes;
}

bool BibleStore::hasPackageFile(const InstalledVersion &version) const
{
    const QFileInfo file(packagePath(version.info.id));
    return !version.info.id.isEmpty() && file.isFile() && file.size() == version.bytes;
}

bool BibleStore::install(const DownloadedPackage &downloaded, const QString &listedChecksum)
{
    InstalledVersion entry;
    entry.info = downloaded.package.version();
    entry.info.checksum = listedChecksum.isEmpty() ? downloaded.etag : listedChecksum;
    entry.sha256 = sha256Of(downloaded.bytes);
    entry.bytes = downloaded.bytes.size();
    entry.installedAt = QDateTime::currentDateTimeUtc();
    if (entry.info.id.isEmpty())
        return false;
    const QString path = packagePath(entry.info.id);
    const std::optional<QByteArray> previous = readFile(path);
    if (!writeFile(path, downloaded.bytes))
        return false;
    if (!saveInstalled(withEntry(indexEntries(), entry))) {
        restoreFile(path, previous);
        return false;
    }
    ++m_revision;
    return true;
}

bool BibleStore::remove(const QString &id)
{
    QList<InstalledVersion> versions = indexEntries();
    const qsizetype removed = versions.removeIf([&id](const InstalledVersion &version) { return version.info.id == id; });
    if (removed == 0 || !saveInstalled(versions))
        return false;
    QFile::remove(packagePath(id));
    ++m_revision;
    return true;
}

qint64 BibleStore::diskUsageBytes() const
{
    qint64 total = 0;
    QDirIterator it(m_root, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        total += it.fileInfo().size();
    }
    return total;
}

plugincommon::JsonFile BibleStore::catalogFile() const
{
    return plugincommon::JsonFile(QDir(m_root).filePath(CatalogName));
}

plugincommon::JsonFile BibleStore::installedFile() const
{
    return plugincommon::JsonFile(QDir(m_root).filePath(InstalledName));
}

bool BibleStore::saveInstalled(const QList<InstalledVersion> &versions) const
{
    QJsonArray items;
    for (const InstalledVersion &version : versions)
        items.append(toJson(version));
    return installedFile().write({{VersionsKey, items}});
}

} // namespace fourclip::biblia
