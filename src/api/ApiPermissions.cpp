#include "ApiPermissions.h"

#include <utility>

namespace fourclip {

namespace {

// A tabela das permissões: nova permissão = uma linha aqui.
constexpr std::pair<ApiPermission, const char *> Entries[] = {
    {ApiPermission::Read, "read"},
    {ApiPermission::Inputs, "inputs"},
    {ApiPermission::Broadcast, "broadcast"},
    {ApiPermission::Audio, "audio"},
};

} // namespace

const QList<ApiPermission> &apiPermissionList()
{
    static const QList<ApiPermission> list = [] {
        QList<ApiPermission> all;
        for (const auto &[permission, key] : Entries)
            all.append(permission);
        return all;
    }();
    return list;
}

ApiPermissions allApiPermissions()
{
    ApiPermissions all;
    for (const ApiPermission permission : apiPermissionList())
        all |= permission;
    return all;
}

ApiPermissions mobileAppPermissions()
{
    return allApiPermissions() & ~ApiPermissions(ApiPermission::Broadcast);
}

QString apiPermissionKey(ApiPermission permission)
{
    for (const auto &[each, key] : Entries) {
        if (each == permission)
            return QLatin1String(key);
    }
    return {};
}

std::optional<ApiPermission> apiPermissionFromKey(const QString &key)
{
    for (const auto &[permission, each] : Entries) {
        if (key == QLatin1String(each))
            return permission;
    }
    return std::nullopt;
}

QStringList apiPermissionKeys(ApiPermissions permissions)
{
    QStringList keys;
    for (const ApiPermission permission : apiPermissionList()) {
        if (permissions.testFlag(permission))
            keys.append(apiPermissionKey(permission));
    }
    return keys;
}

ApiPermissions apiPermissionsFromKeys(const QStringList &keys)
{
    ApiPermissions permissions;
    for (const QString &key : keys) {
        if (const std::optional<ApiPermission> permission = apiPermissionFromKey(key))
            permissions |= *permission;
    }
    return permissions;
}

} // namespace fourclip
