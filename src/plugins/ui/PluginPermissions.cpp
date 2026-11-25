#include "PluginPermissions.h"

#include <QCoreApplication>
#include <QVariantMap>

namespace fourclip::PluginPermissions {

namespace {

const QLatin1String NetworkPrefix("network:");

QString text(const char *source)
{
    return QCoreApplication::translate("PluginPermissions", source);
}

QString describeNetwork(const QString &permission)
{
    const QString host = permission.mid(NetworkPrefix.size()).trimmed();
    if (host.isEmpty())
        return permission;
    return text(QT_TRANSLATE_NOOP("PluginPermissions", "Internet: só %1")).arg(host);
}

} // namespace

QString describe(const QString &permission)
{
    if (permission.startsWith(NetworkPrefix))
        return describeNetwork(permission);
    if (permission == QLatin1String("secrets"))
        return text(QT_TRANSLATE_NOOP("PluginPermissions", "Guarda senhas e chaves no cofre do 4clip"));
    if (permission == QLatin1String("storage"))
        return text(QT_TRANSLATE_NOOP("PluginPermissions", "Guarda arquivos numa pasta própria"));
    if (permission == QLatin1String("localServer"))
        return text(QT_TRANSLATE_NOOP("PluginPermissions", "Abre um servidor local neste computador"));
    return permission;
}

QVariantList describeAll(const QStringList &permissions)
{
    QVariantList result;
    for (const QString &permission : permissions)
        result.append(QVariantMap{{QStringLiteral("permission"), permission},
                                  {QStringLiteral("text"), describe(permission)}});
    return result;
}

} // namespace fourclip::PluginPermissions
