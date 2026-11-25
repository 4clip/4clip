#include "LicenseDocument.h"

#include "LicenseKeys.h"
#include "Ed25519Verifier.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QTimeZone>

namespace fourclip {

namespace {

constexpr auto Base64Url = QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals;

std::optional<LicenseDocument::Access> accessFrom(const QString &value)
{
    using Access = LicenseDocument::Access;
    if (value == QLatin1String("trial"))
        return Access::Trial;
    if (value == QLatin1String("active"))
        return Access::Active;
    if (value == QLatin1String("grace"))
        return Access::Grace;
    if (value == QLatin1String("cancelled"))
        return Access::Cancelled;
    if (value == QLatin1String("expired"))
        return Access::Expired;
    return std::nullopt;
}

QDateTime timeFrom(const QJsonValue &value)
{
    return value.isDouble() ? QDateTime::fromSecsSinceEpoch(value.toInteger(), QTimeZone::UTC) : QDateTime();
}

std::optional<LicenseDocument> documentFrom(const QJsonObject &json)
{
    const auto access = accessFrom(json.value(QLatin1String("state")).toString());
    LicenseDocument document;
    document.keyId = json.value(QLatin1String("kid")).toString();
    document.account = json.value(QLatin1String("sub")).toString();
    document.machine = json.value(QLatin1String("machine")).toString();
    document.plan = json.value(QLatin1String("plan")).toString();
    document.until = timeFrom(json.value(QLatin1String("until")));
    document.renews = json.value(QLatin1String("renews")).toBool();
    document.issuedAt = timeFrom(json.value(QLatin1String("iat")));
    document.expiresAt = timeFrom(json.value(QLatin1String("exp")));
    const bool complete = access && !document.machine.isEmpty() && document.issuedAt.isValid()
                          && document.expiresAt.isValid();
    if (json.value(QLatin1String("v")).toInt() != LicenseDocument::FormatVersion || !complete)
        return std::nullopt;
    document.access = *access;
    return document;
}

} // namespace

std::optional<LicenseDocument> LicenseDocument::verify(const QByteArray &token, const LicenseKeys &keys)
{
    const QList<QByteArray> parts = token.split('.');
    if (parts.size() != 2)
        return std::nullopt;
    const QByteArray payload = QByteArray::fromBase64(parts[0], Base64Url);
    const QByteArray signature = QByteArray::fromBase64(parts[1], Base64Url);
    const QJsonObject json = QJsonDocument::fromJson(payload).object();
    const QByteArray key = keys.publicKey(json.value(QLatin1String("kid")).toString());
    if (key.isEmpty() || !plugin::packages::Ed25519Verifier::verifyWith(key, payload, signature))
        return std::nullopt;
    return documentFrom(json);
}

} // namespace fourclip
