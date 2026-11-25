#include "LibraryStore.h"

#include "ApiJson.h"
#include "ImageFormat.h"
#include "LibraryLogging.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QSaveFile>

#include <algorithm>

namespace fourclip::meuhinario {

namespace {

const QLatin1String AccountFile("account.json"), SettingsFile("settings.json");
const QLatin1String HymnalsFile("hymnals.json"), HymnsFile("hymns.json");
const QLatin1String ImagesDir("images"), PackagesDir("hymnals");
const QLatin1String ListKey("items"), OfflineKey("offline");
const QStringList ImageExtensions{QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("webp")};

QJsonArray itemsOf(const JsonFile &file)
{
    return file.read().value_or(QJsonObject()).value(ListKey).toArray();
}

bool writeItems(const JsonFile &file, const QJsonArray &items)
{
    return file.write({{ListKey, items}});
}

// Junta hinos por id, ficando com a versão de updated_at mais recente.
void mergeHymns(QList<Hymn> &into, QHash<int, qsizetype> &index, const QList<Hymn> &hymns)
{
    for (const Hymn &hymn : hymns) {
        const auto found = index.constFind(hymn.id);
        if (found == index.cend()) {
            index.insert(hymn.id, into.size());
            into.append(hymn);
        } else if (hymn.updatedAt > into[*found].updatedAt) {
            into[*found] = hymn;
        }
    }
}

} // namespace

LibraryStore::LibraryStore(QString rootDir)
    : m_root(std::move(rootDir))
{
}

std::optional<Account> LibraryStore::account() const
{
    const auto object = file(AccountFile).read();
    if (!object)
        return std::nullopt;
    const Account account = ApiJson::accountFromJson(*object);
    return account.id > 0 ? std::optional(account) : std::nullopt;
}

bool LibraryStore::saveAccount(const Account &account)
{
    return file(AccountFile).write(ApiJson::toJson(account));
}

QList<PresentationSetting> LibraryStore::settings() const
{
    QList<PresentationSetting> settings
        = ApiJson::listFromJson<PresentationSetting>(itemsOf(file(SettingsFile)), ApiJson::settingFromJson);
    for (PresentationSetting &setting : settings)
        setting.backgroundImageFile = setting.hasBackgroundImage ? imageFile(setting.id) : QString();
    return settings;
}

bool LibraryStore::saveSettings(const QList<PresentationSetting> &fresh)
{
    QHash<int, bool> keepsImage;
    QList<PresentationSetting> kept;
    for (PresentationSetting setting : fresh) {
        setting.removed = false; // voltou para a conta (ou nunca saiu)
        keepsImage.insert(setting.id, setting.hasBackgroundImage);
        kept.append(setting);
    }
    for (PresentationSetting old : settings()) {
        const auto found = keepsImage.constFind(old.id);
        if (found == keepsImage.cend()) {
            old.removed = true; // cópia guardada para os inputs que já a usam; a imagem fica
            kept.append(old);
        } else if (!found.value()) {
            removeImages(old.id);
        }
    }
    return writeItems(file(SettingsFile), ApiJson::toJsonArray(kept));
}

QString LibraryStore::imageFile(int settingId) const
{
    for (const QString &extension : ImageExtensions) {
        const QString path = QDir(imagesDir()).filePath(QStringLiteral("%1.%2").arg(settingId).arg(extension));
        if (QFile::exists(path))
            return path;
    }
    return {};
}

bool LibraryStore::saveImage(int settingId, const BackgroundImage &image)
{
    if (settingId <= 0 || !ImageFormat::isKnownExtension(image.extension) || !QDir().mkpath(imagesDir()))
        return false;
    removeImages(settingId);
    QSaveFile out(QDir(imagesDir()).filePath(QStringLiteral("%1.%2").arg(settingId).arg(image.extension)));
    if (!out.open(QIODevice::WriteOnly))
        return false;
    out.write(image.bytes);
    return out.commit();
}

QList<Hymnal> LibraryStore::hymnals() const
{
    QList<Hymnal> hymnals;
    for (const HymnalEntry &entry : hymnalEntries())
        hymnals.append(entry.hymnal);
    return hymnals;
}

bool LibraryStore::saveHymnals(const QList<Hymnal> &hymnals)
{
    const QList<int> offline = offlineHymnalIds();
    QList<HymnalEntry> entries;
    for (const Hymnal &hymnal : hymnals)
        entries.append({hymnal, offline.contains(hymnal.id)});
    for (int id : offline) {
        if (std::none_of(hymnals.cbegin(), hymnals.cend(), [id](const Hymnal &h) { return h.id == id; }))
            removePackage(id);
    }
    return saveHymnalEntries(entries);
}

bool LibraryStore::setOffline(int hymnalId, bool on)
{
    QList<HymnalEntry> entries = hymnalEntries();
    const auto entry = std::find_if(entries.begin(), entries.end(),
        [hymnalId](const HymnalEntry &e) { return e.hymnal.id == hymnalId; });
    if (entry == entries.end())
        return false;
    entry->offline = on;
    if (!on)
        removePackage(hymnalId);
    return saveHymnalEntries(entries);
}

bool LibraryStore::isOffline(int hymnalId) const
{
    return offlineHymnalIds().contains(hymnalId);
}

QList<int> LibraryStore::offlineHymnalIds() const
{
    QList<int> ids;
    for (const HymnalEntry &entry : hymnalEntries()) {
        if (entry.offline)
            ids.append(entry.hymnal.id);
    }
    return ids;
}

std::optional<HymnalPackage> LibraryStore::package(int hymnalId) const
{
    const auto object = packageFile(hymnalId).read();
    if (!object)
        return std::nullopt;
    const HymnalPackage package = ApiJson::packageFromJson(*object);
    return package.hymnal.id == hymnalId ? std::optional(package) : std::nullopt;
}

bool LibraryStore::savePackage(const HymnalPackage &package)
{
    if (!isOffline(package.hymnal.id))
        return false;
    ++m_revision;
    return packageFile(package.hymnal.id).write(ApiJson::toJson(package));
}

QList<Hymn> LibraryStore::looseHymns() const
{
    return ApiJson::listFromJson<Hymn>(itemsOf(file(HymnsFile)), ApiJson::hymnFromJson);
}

bool LibraryStore::upsertHymn(const Hymn &hymn)
{
    if (hymn.id <= 0)
        return false;
    QList<Hymn> hymns = looseHymns();
    const auto found = std::find_if(hymns.begin(), hymns.end(), [&hymn](const Hymn &h) { return h.id == hymn.id; });
    if (found == hymns.end())
        hymns.append(hymn);
    else
        *found = hymn;
    return saveLooseHymns(hymns);
}

bool LibraryStore::removeHymn(int hymnId)
{
    QList<Hymn> hymns = looseHymns();
    const qsizetype removed = hymns.removeIf([hymnId](const Hymn &h) { return h.id == hymnId; });
    return removed > 0 && saveLooseHymns(hymns);
}

QList<Hymn> LibraryStore::allHymns() const
{
    QList<Hymn> hymns;
    QHash<int, qsizetype> index;
    for (int hymnalId : offlineHymnalIds()) {
        if (const auto stored = package(hymnalId))
            mergeHymns(hymns, index, stored->hymns);
    }
    mergeHymns(hymns, index, looseHymns());
    return hymns;
}

std::optional<Hymn> LibraryStore::hymn(int hymnId) const
{
    const QList<Hymn> hymns = allHymns();
    const auto found = std::find_if(hymns.cbegin(), hymns.cend(), [hymnId](const Hymn &h) { return h.id == hymnId; });
    return found == hymns.cend() ? std::nullopt : std::optional(*found);
}

QList<Hymn> LibraryStore::hymnsOf(int hymnalId) const
{
    QList<Hymn> hymns = allHymns();
    hymns.removeIf([hymnalId](const Hymn &h) { return h.hymnalId != hymnalId; });
    return hymns;
}

qint64 LibraryStore::diskUsageBytes() const
{
    qint64 total = 0;
    QDirIterator files(m_root, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (files.hasNext())
        total += files.nextFileInfo().size();
    return total;
}

bool LibraryStore::clear()
{
    ++m_revision;
    bool ok = true;
    for (const QLatin1String &name : {AccountFile, SettingsFile, HymnalsFile, HymnsFile})
        ok = file(name).remove() && ok;
    for (const QLatin1String &name : {ImagesDir, PackagesDir})
        ok = QDir(QDir(m_root).filePath(name)).removeRecursively() && ok;
    qCInfo(lcMeuHinario) << "biblioteca local apagada" << ok;
    return ok;
}

QList<LibraryStore::HymnalEntry> LibraryStore::hymnalEntries() const
{
    QList<HymnalEntry> entries;
    for (const QJsonValue &value : itemsOf(file(HymnalsFile))) {
        const QJsonObject object = value.toObject();
        const Hymnal hymnal = ApiJson::hymnalFromJson(object);
        if (hymnal.id > 0)
            entries.append({hymnal, object.value(OfflineKey).toBool()});
    }
    return entries;
}

bool LibraryStore::saveHymnalEntries(const QList<HymnalEntry> &entries)
{
    QJsonArray items;
    for (const HymnalEntry &entry : entries) {
        QJsonObject object = ApiJson::toJson(entry.hymnal);
        object.insert(OfflineKey, entry.offline);
        items.append(object);
    }
    ++m_revision;
    return writeItems(file(HymnalsFile), items);
}

bool LibraryStore::saveLooseHymns(const QList<Hymn> &hymns)
{
    ++m_revision;
    return writeItems(file(HymnsFile), ApiJson::toJsonArray(hymns));
}

void LibraryStore::removeImages(int settingId)
{
    for (QString path = imageFile(settingId); !path.isEmpty(); path = imageFile(settingId)) {
        if (!QFile::remove(path))
            return;
    }
}

void LibraryStore::removePackage(int hymnalId)
{
    ++m_revision;
    packageFile(hymnalId).remove();
}

JsonFile LibraryStore::file(const QString &name) const
{
    return JsonFile(QDir(m_root).filePath(name));
}

JsonFile LibraryStore::packageFile(int hymnalId) const
{
    return JsonFile(QDir(m_root).filePath(QStringLiteral("%1/%2.json").arg(PackagesDir).arg(hymnalId)));
}

QString LibraryStore::imagesDir() const
{
    return QDir(m_root).filePath(ImagesDir);
}

} // namespace fourclip::meuhinario
