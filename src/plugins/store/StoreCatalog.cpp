#include "StoreCatalog.h"

#include "StoreJson.h"
#include "StoreLogging.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QSet>

namespace fourclip::store {

namespace {

std::optional<StoreCatalogEntry> parseEntry(const QJsonObject &o)
{
    const std::optional<StoreRelease> latest = json::release(o.value(QLatin1String("latest")));
    StoreCatalogEntry entry;
    entry.id = o.value(QLatin1String("id")).toString();
    entry.name = o.value(QLatin1String("name")).toString();
    if (!json::isPluginId(entry.id) || entry.name.isEmpty() || !latest)
        return std::nullopt;
    entry.summary = o.value(QLatin1String("summary")).toString();
    entry.icon = QUrl(o.value(QLatin1String("icon")).toString());
    entry.category = o.value(QLatin1String("category")).toString();
    entry.publisher = json::publisher(o.value(QLatin1String("publisher")));
    entry.latest = *latest;
    entry.recalled = json::stringList(o.value(QLatin1String("recalled")));
    return entry;
}

} // namespace

StoreResult<StoreCatalog> StoreCatalog::parse(const QByteArray &json)
{
    const StoreResult<QJsonObject> root = json::parseObject(json);
    if (!root.ok())
        return StoreResult<StoreCatalog>::failure(root.error());
    const QJsonValue plugins = root.value().value(QLatin1String("plugins"));
    if (!plugins.isArray())
        return StoreResult<StoreCatalog>::failure(json::invalidDataMessage());

    StoreCatalog catalog;
    catalog.generatedAt = json::dateTime(root.value().value(QLatin1String("generatedAt")));
    QSet<QString> seen;
    for (const QJsonValue &item : plugins.toArray()) {
        std::optional<StoreCatalogEntry> entry = parseEntry(item.toObject());
        if (!entry || seen.contains(entry->id)) {
            qCWarning(lcPluginStore) << "Item do catálogo ignorado:" << item.toObject().value(QLatin1String("id"));
            continue;
        }
        seen.insert(entry->id);
        catalog.plugins.append(std::move(*entry));
    }
    return StoreResult<StoreCatalog>::success(std::move(catalog));
}

const StoreCatalogEntry *StoreCatalog::find(const QString &id) const
{
    for (const StoreCatalogEntry &entry : plugins) {
        if (entry.id == id)
            return &entry;
    }
    return nullptr;
}

} // namespace fourclip::store
