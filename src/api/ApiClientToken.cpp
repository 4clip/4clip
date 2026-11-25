#include "ApiClientToken.h"

namespace fourclip {

namespace {

const QString NameKey = QStringLiteral("name");
const QString PermissionsKey = QStringLiteral("permissions");
const QString CreatedAtKey = QStringLiteral("createdAt");
const QString LastUsedAtKey = QStringLiteral("lastUsedAt");

QString isoText(const QDateTime &time)
{
    return time.isValid() ? time.toUTC().toString(Qt::ISODate) : QString();
}

QDateTime fromIso(const QVariant &value)
{
    return QDateTime::fromString(value.toString(), Qt::ISODate);
}

} // namespace

QVariantMap ApiClientToken::toMap() const
{
    return {
        {NameKey, name},
        {PermissionsKey, apiPermissionKeys(permissions)},
        {CreatedAtKey, isoText(createdAt)},
        {LastUsedAtKey, isoText(lastUsedAt)},
    };
}

ApiClientToken ApiClientToken::fromMap(const QString &id, const QVariantMap &map)
{
    ApiClientToken token;
    token.id = id;
    token.name = map.value(NameKey).toString();
    token.permissions = apiPermissionsFromKeys(map.value(PermissionsKey).toStringList());
    token.createdAt = fromIso(map.value(CreatedAtKey));
    token.lastUsedAt = fromIso(map.value(LastUsedAtKey));
    return token;
}

bool ApiGrant::isPrincipal() const
{
    return tokenId == ApiPrincipalTokenId;
}

} // namespace fourclip
