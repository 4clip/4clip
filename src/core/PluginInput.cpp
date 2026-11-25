#include "PluginInput.h"

namespace fourclip {
namespace PluginInput {

namespace {

const QString PluginKey = QStringLiteral("plugin");
const QString TypeKey = QStringLiteral("type");
const QString StateKey = QStringLiteral("state");

} // namespace

bool isValid(const Input &input)
{
    return input.kind == InputKind::Plugin && !pluginOf(input).isEmpty() && !typeOf(input).isEmpty();
}

bool isPlugin(const Input &input, const QString &pluginId)
{
    return input.kind == InputKind::Plugin && pluginOf(input) == pluginId;
}

QString pluginOf(const Input &input)
{
    return input.settings.value(PluginKey).toString();
}

QString typeOf(const Input &input)
{
    return input.settings.value(TypeKey).toString();
}

QVariantMap stateOf(const Input &input)
{
    return input.settings.value(StateKey).toMap();
}

void setState(Input &input, const QVariantMap &state)
{
    input.settings.insert(StateKey, state);
}

QVariantMap settingsFor(const QString &pluginId, const QString &typeId, const QVariantMap &state)
{
    return {{PluginKey, pluginId}, {TypeKey, typeId}, {StateKey, state}};
}

} // namespace PluginInput
} // namespace fourclip
