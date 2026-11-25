#include "ApiJson.h"

#include "JsonValues.h"

#include <QRegularExpression>

namespace fourclip::meuhinario::ApiJson {

using namespace JsonValues;

Hymnal hymnalFromJson(const QJsonObject &object)
{
    Hymnal hymnal;
    hymnal.id = toInt(object.value(QLatin1String("id")));
    hymnal.name = toText(object.value(QLatin1String("name")));
    hymnal.title = toText(object.value(QLatin1String("title")));
    hymnal.hymnCount = qMax(0, toInt(object.value(QLatin1String("hymns_count"))));
    // A API diz de quem é o hinário por user_id; o cache guarda só o booleano.
    hymnal.personal = toInt(object.value(QLatin1String("user_id"))) > 0
        || toBool(object.value(QLatin1String("is_personal")));
    return hymnal;
}

QJsonObject toJson(const Hymnal &hymnal)
{
    return {
        {QStringLiteral("id"), hymnal.id},
        {QStringLiteral("name"), hymnal.name},
        {QStringLiteral("title"), hymnal.title},
        {QStringLiteral("hymns_count"), hymnal.hymnCount},
        {QStringLiteral("is_personal"), hymnal.personal},
    };
}

Hymn hymnFromJson(const QJsonObject &object)
{
    const QJsonObject hymnal = object.value(QLatin1String("hymnal")).toObject();
    Hymn hymn;
    hymn.id = toInt(object.value(QLatin1String("id")));
    hymn.number = qMax(0, toInt(object.value(QLatin1String("number"))));
    hymn.position = qMax(0, toInt(object.value(QLatin1String("position"))));
    hymn.name = toText(object.value(QLatin1String("name")));
    hymn.lyric = toText(object.value(QLatin1String("lyric")));
    hymn.hymnalId = toInt(hymnal.value(QLatin1String("id")));
    hymn.hymnalName = toText(hymnal.value(QLatin1String("name")));
    hymn.favorite = toBool(object.value(QLatin1String("is_favorite")));
    hymn.personal = toBool(object.value(QLatin1String("is_personal")));
    hymn.updatedAt = dateFromJson(object.value(QLatin1String("updated_at")));
    return hymn;
}

QJsonObject toJson(const Hymn &hymn)
{
    const QJsonObject hymnal{{QStringLiteral("id"), hymn.hymnalId}, {QStringLiteral("name"), hymn.hymnalName}};
    return {
        {QStringLiteral("id"), hymn.id},
        {QStringLiteral("name"), hymn.name},
        {QStringLiteral("number"), hymn.number},
        {QStringLiteral("position"), hymn.position > 0 ? QJsonValue(hymn.position) : QJsonValue()},
        {QStringLiteral("lyric"), hymn.lyric},
        {QStringLiteral("hymnal"), hymnal},
        {QStringLiteral("is_favorite"), hymn.favorite},
        {QStringLiteral("is_personal"), hymn.personal},
        {QStringLiteral("updated_at"), dateToJson(hymn.updatedAt)},
    };
}

HymnalPackage packageFromJson(const QJsonObject &object)
{
    const QJsonObject hymnal = object.value(QLatin1String("hymnal")).toObject();
    HymnalPackage package;
    package.hymnal = hymnalFromJson(hymnal);
    package.updatedAt = dateFromJson(hymnal.value(QLatin1String("updated_at")));
    package.hymns = listFromJson<Hymn>(object.value(QLatin1String("hymns")).toArray(), hymnFromJson);
    package.hymnal.hymnCount = int(package.hymns.size());
    package.checksum = toText(object.value(QLatin1String("checksum")));
    package.generatedAt = dateFromJson(object.value(QLatin1String("generated_at")));
    return package;
}

QJsonObject toJson(const HymnalPackage &package)
{
    QJsonObject hymnal = toJson(package.hymnal);
    hymnal.insert(QStringLiteral("updated_at"), dateToJson(package.updatedAt));
    return {
        {QStringLiteral("hymnal"), hymnal},
        {QStringLiteral("hymns"), toJsonArray(package.hymns)},
        {QStringLiteral("checksum"), package.checksum},
        {QStringLiteral("generated_at"), dateToJson(package.generatedAt)},
    };
}

HymnPage hymnPageFromJson(const QJsonObject &object)
{
    HymnPage page;
    page.hymns = listFromJson<Hymn>(object.value(QLatin1String("data")).toArray(), hymnFromJson);
    page.currentPage = qMax(1, toInt(object.value(QLatin1String("current_page")), 1));
    page.lastPage = qMax(page.currentPage, toInt(object.value(QLatin1String("last_page")), 1));
    return page;
}

Account accountFromJson(const QJsonObject &object)
{
    return {toInt(object.value(QLatin1String("id"))), toText(object.value(QLatin1String("name"))),
        toText(object.value(QLatin1String("email")))};
}

QJsonObject toJson(const Account &account)
{
    return {
        {QStringLiteral("id"), account.id},
        {QStringLiteral("name"), account.name},
        {QStringLiteral("email"), account.email},
    };
}

DeviceCode deviceCodeFromJson(const QJsonObject &object)
{
    DeviceCode code;
    code.deviceCode = toText(object.value(QLatin1String("device_code")));
    code.userCode = toText(object.value(QLatin1String("user_code")));
    code.verificationUri = toText(object.value(QLatin1String("verification_uri")));
    code.verificationUriComplete = toText(object.value(QLatin1String("verification_uri_complete")));
    code.expiresInSeconds = qMax(0, toInt(object.value(QLatin1String("expires_in"))));
    code.intervalSeconds = qMax(1, toInt(object.value(QLatin1String("interval")), 5));
    return code;
}

DeviceGrant deviceGrantFromJson(const QJsonObject &object)
{
    return {toText(object.value(QLatin1String("token"))), dateFromJson(object.value(QLatin1String("expires_at"))),
        accountFromJson(object.value(QLatin1String("user")).toObject())};
}

QDateTime dateFromJson(const QJsonValue &value)
{
    // O Laravel manda microssegundos ("…00.000000Z"); o Qt lê até milissegundos.
    static const QRegularExpression ExtraFraction(QStringLiteral("(\\.\\d{3})\\d+"));
    QString text = value.toString().trimmed();
    text.replace(ExtraFraction, QStringLiteral("\\1"));
    QDateTime date = QDateTime::fromString(text, Qt::ISODateWithMs);
    return date.isValid() ? date.toUTC() : QDateTime();
}

QString dateToJson(const QDateTime &date)
{
    return date.isValid() ? date.toUTC().toString(Qt::ISODateWithMs) : QString();
}

} // namespace fourclip::meuhinario::ApiJson
