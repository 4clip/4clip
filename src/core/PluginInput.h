#pragma once

#include "Input.h"

#include <QString>
#include <QVariantMap>

namespace fourclip {

// Input de plugin (InputKind::Plugin): em `settings`, "plugin" é o id do manifesto,
// "type" o tipo de input dele e "state" o mapa que o plugin guarda. O 4clip não lê o estado.
namespace PluginInput {

bool isValid(const Input &input);
bool isPlugin(const Input &input, const QString &pluginId);
QString pluginOf(const Input &input);
QString typeOf(const Input &input);
QVariantMap stateOf(const Input &input);
void setState(Input &input, const QVariantMap &state);
// Configurações de um input novo do tipo.
QVariantMap settingsFor(const QString &pluginId, const QString &typeId, const QVariantMap &state = {});

} // namespace PluginInput
} // namespace fourclip
