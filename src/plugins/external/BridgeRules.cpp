#include "BridgeRules.h"

#include "BridgeCodec.h"
#include "PackageQml.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

namespace fourclip::BridgeRules {

namespace {

QString declaredOrEmpty(const QString &actionId, const ExternalPluginSpec &spec)
{
    return spec.declaredActions.contains(actionId) ? actionId : QString();
}

QUrl packageOrEmpty(const QUrl &requested, const PackageQml &qml)
{
    return requested.isEmpty() ? QUrl() : qml.resolve(requested.toString());
}

bool isOwnLocalPage(const QUrl &url, int localPort)
{
    return localPort > 0 && url.isValid() && url.scheme() == QLatin1String("http")
        && url.host() == QLatin1String("127.0.0.1") && url.port() == localPort && url.userInfo().isEmpty();
}

} // namespace

bool acceptsApi(int apiVersion)
{
    return apiVersion == plugin::ApiVersion; // o canal muda junto com a versão (PluginBridge.rep)
}

bool fitsLimit(const QVariantMap &map)
{
    const QJsonObject json = QJsonObject::fromVariantMap(map);
    return QJsonDocument(json).toJson(QJsonDocument::Compact).size() <= MaxMapJsonBytes;
}

bool isInside(const QString &folder, const QString &file)
{
    const QString root = QFileInfo(folder).canonicalFilePath();
    const QFileInfo info(file);
    const QString path = info.canonicalFilePath();
    if (root.isEmpty() || path.isEmpty() || !info.isFile())
        return false;
    return path.startsWith(root + QLatin1Char('/'));
}

bool owns(const plugin::PluginHost &host, InputId input)
{
    const QList<plugin::InputRef> inputs = host.inputs();
    return std::any_of(inputs.cbegin(), inputs.cend(),
                       [input](const plugin::InputRef &ref) { return ref.id == input; });
}

bool mayUseSecrets(const ExternalPluginSpec &spec)
{
    return spec.manifest.permissions.contains(SecretsPermission);
}

bool mayServeLocally(const ExternalPluginSpec &spec)
{
    return spec.manifest.permissions.contains(LocalServerPermission);
}

bool isValidSecretKey(const QString &key)
{
    return !key.isEmpty() && key.size() <= MaxSecretKeyLength;
}

std::optional<plugin::InputType> inputType(const QVariantMap &map, const ExternalPluginSpec &spec,
                                           const PackageQml &qml)
{
    if (!fitsLimit(map))
        return std::nullopt;
    plugin::InputType type = plugin::bridge::inputTypeFromMap(map);
    if (!spec.declaredInputTypes.contains(type.typeId) || type.name.isEmpty())
        return std::nullopt;
    type.cardActions.removeIf([&](const QString &id) { return !spec.declaredActions.contains(id); });
    type.nextAction = declaredOrEmpty(type.nextAction, spec);
    type.previousAction = declaredOrEmpty(type.previousAction, spec);
    type.firstAction = declaredOrEmpty(type.firstAction, spec);
    type.formQml = packageOrEmpty(type.formQml, qml);
    type.tabQml = packageOrEmpty(type.tabQml, qml);
    return type;
}

std::optional<plugin::Action> action(const QVariantMap &map, const ExternalPluginSpec &spec)
{
    if (!fitsLimit(map))
        return std::nullopt;
    const plugin::Action action = plugin::bridge::actionFromMap(map);
    if (!spec.declaredActions.contains(action.id) || action.label.isEmpty())
        return std::nullopt;
    return action;
}

std::optional<plugin::WebPage> webPage(const QVariantMap &map, const ExternalPluginSpec &spec, int localPort)
{
    if (!fitsLimit(map))
        return std::nullopt;
    const plugin::WebPage page = plugin::bridge::webPageFromMap(map);
    if (page.url.isEmpty())
        return page;
    if (!mayServeLocally(spec) || page.url.toString().size() > MaxWebPageUrlLength || !isOwnLocalPage(page.url, localPort))
        return std::nullopt;
    return page;
}

} // namespace fourclip::BridgeRules
