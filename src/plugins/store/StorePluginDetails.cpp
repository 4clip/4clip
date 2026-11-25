#include "StorePluginDetails.h"

#include "StoreJson.h"

#include <QJsonArray>
#include <QJsonObject>

namespace fourclip::store {

namespace {

QString text(const QJsonObject &o, const char *key)
{
    return o.value(QLatin1String(key)).toString();
}

// Lê cada objeto de `array` com `read`; descarta os que voltam vazios.
template<typename T, typename Reader>
QList<T> readList(const QJsonValue &array, Reader read)
{
    QList<T> list;
    const QJsonArray items = array.toArray();
    for (const QJsonValue &item : items) {
        if (std::optional<T> value = read(item.toObject()))
            list.append(std::move(*value));
    }
    return list;
}

std::optional<StoreUsageStep> readStep(const QJsonObject &o)
{
    StoreUsageStep step{text(o, "title"), text(o, "text")};
    return step.title.isEmpty() ? std::nullopt : std::optional(step);
}

std::optional<StorePermission> readPermission(const QJsonObject &o)
{
    StorePermission permission{text(o, "permission"), text(o, "reason")};
    return permission.permission.isEmpty() ? std::nullopt : std::optional(permission);
}

std::optional<StoreScreenshot> readScreenshot(const QJsonObject &o)
{
    StoreScreenshot shot{QUrl(text(o, "url")), text(o, "caption")};
    return shot.url.isEmpty() ? std::nullopt : std::optional(shot);
}

std::optional<StoreVersion> readVersion(const QJsonObject &o)
{
    StoreVersion v{text(o, "version"), json::dateTime(o.value(QLatin1String("releasedAt"))),
                   text(o, "channel"), text(o, "notes"), o.value(QLatin1String("recalled")).toBool()};
    return json::isVersion(v.version) ? std::optional(v) : std::nullopt;
}

StoreCompatibility readCompatibility(const QJsonObject &o)
{
    return {text(o, "fourclipMin"), json::stringList(o.value(QLatin1String("platforms"))),
            json::stringList(o.value(QLatin1String("requirements")))};
}

void readLists(const QJsonObject &o, StorePluginDetails &d)
{
    d.howTo = readList<StoreUsageStep>(o.value(QLatin1String("howTo")), readStep);
    d.permissions = readList<StorePermission>(o.value(QLatin1String("permissions")), readPermission);
    d.screenshots = readList<StoreScreenshot>(o.value(QLatin1String("screenshots")), readScreenshot);
    d.versions = readList<StoreVersion>(o.value(QLatin1String("versions")), readVersion);
}

} // namespace

StoreResult<StorePluginDetails> StorePluginDetails::parse(const QByteArray &json)
{
    const StoreResult<QJsonObject> root = json::parseObject(json);
    if (!root.ok())
        return StoreResult<StorePluginDetails>::failure(root.error());
    const QJsonObject &o = root.value();
    StorePluginDetails d;
    d.id = text(o, "id");
    d.name = text(o, "name");
    if (!json::isPluginId(d.id) || d.name.isEmpty())
        return StoreResult<StorePluginDetails>::failure(json::invalidDataMessage());
    d.summary = text(o, "summary");
    d.description = text(o, "description");
    d.icon = QUrl(text(o, "icon"));
    d.category = text(o, "category");
    d.publisher = json::publisher(o.value(QLatin1String("publisher")));
    d.compatibility = readCompatibility(o.value(QLatin1String("compatibility")).toObject());
    readLists(o, d);
    if (o.contains(QLatin1String("latest")))
        d.latest = json::release(o.value(QLatin1String("latest")));
    return StoreResult<StorePluginDetails>::success(std::move(d));
}

} // namespace fourclip::store
