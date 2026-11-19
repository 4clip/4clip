#include "BridgeRules.h"

#include "BridgeCodec.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

namespace take::BridgeRules {

namespace {

QString declaredOrEmpty(const QString &actionId, const ExternalPluginSpec &spec)
{
    return spec.declaredActions.contains(actionId) ? actionId : QString();
}

} // namespace

bool acceptsApi(int apiVersion)
{
    return apiVersion >= 1 && apiVersion <= plugin::ApiVersion;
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

bool isValidSecretKey(const QString &key)
{
    return !key.isEmpty() && key.size() <= MaxSecretKeyLength;
}

std::optional<plugin::InputType> inputType(const QVariantMap &map, const ExternalPluginSpec &spec)
{
    if (!fitsLimit(map))
        return std::nullopt;
    plugin::InputType type = plugin::bridge::inputTypeFromMap(map);
    if (!spec.declaredInputTypes.contains(type.typeId) || type.name.isEmpty())
        return std::nullopt;
    type.cardActions.removeIf([&](const QString &id) { return !spec.declaredActions.contains(id); });
    type.nextAction = declaredOrEmpty(type.nextAction, spec);
    type.previousAction = declaredOrEmpty(type.previousAction, spec);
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

} // namespace take::BridgeRules
