#include "StoreJson.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QRegularExpression>

namespace fourclip::store::json {

namespace {

constexpr int MaxPluginIdLength = 100;
constexpr int Sha256HexLength = 64;

bool isValidRelease(const StoreRelease &r)
{
    return isVersion(r.version) && r.apiMin > 0 && r.apiMin <= r.apiMax && r.size > 0
        && isSha256(r.sha256) && r.url.isValid() && !r.url.isEmpty() && !r.signature.isEmpty();
}

} // namespace

QString invalidDataMessage()
{
    return QCoreApplication::translate("PluginStore", "A loja respondeu com dados inválidos.");
}

StoreResult<QJsonObject> parseObject(const QByteArray &bytes)
{
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        return StoreResult<QJsonObject>::failure(invalidDataMessage());
    return StoreResult<QJsonObject>::success(document.object());
}

bool isPluginId(const QString &id)
{
    static const QRegularExpression pattern(QStringLiteral("^[a-z0-9]+(\\.[a-z0-9-]+)+$"));
    return id.size() <= MaxPluginIdLength && pattern.match(id).hasMatch();
}

bool isVersion(const QString &version)
{
    static const QRegularExpression pattern(QStringLiteral("^\\d{1,6}\\.\\d{1,6}\\.\\d{1,6}$"));
    return pattern.match(version).hasMatch();
}

bool isSha256(const QString &hex)
{
    static const QRegularExpression pattern(QStringLiteral("^[0-9a-fA-F]+$"));
    return hex.size() == Sha256HexLength && pattern.match(hex).hasMatch();
}

QStringList stringList(const QJsonValue &value)
{
    QStringList list;
    const QJsonArray array = value.toArray();
    for (const QJsonValue &item : array) {
        if (item.isString())
            list.append(item.toString());
    }
    return list;
}

QDateTime dateTime(const QJsonValue &value)
{
    return QDateTime::fromString(value.toString(), Qt::ISODate);
}

// Aceita o nome solto ("Meu Hinário") ou o objeto { name, site, verified }.
StorePublisher publisher(const QJsonValue &value)
{
    if (value.isString())
        return {value.toString(), {}, false};
    const QJsonObject object = value.toObject();
    return {object.value(QLatin1String("name")).toString(),
            QUrl(object.value(QLatin1String("site")).toString()),
            object.value(QLatin1String("verified")).toBool()};
}

std::optional<StoreRelease> release(const QJsonValue &value)
{
    const QJsonObject o = value.toObject();
    StoreRelease r;
    r.version = o.value(QLatin1String("version")).toString();
    r.apiMin = o.value(QLatin1String("apiMin")).toInt();
    r.apiMax = o.value(QLatin1String("apiMax")).toInt();
    r.size = o.value(QLatin1String("size")).toInteger();
    r.sha256 = o.value(QLatin1String("sha256")).toString().toLower();
    r.url = QUrl(o.value(QLatin1String("url")).toString());
    r.signature = o.value(QLatin1String("signature")).toString();
    r.releasedAt = dateTime(o.value(QLatin1String("releasedAt")));
    if (!isValidRelease(r))
        return std::nullopt;
    return r;
}

} // namespace fourclip::store::json
