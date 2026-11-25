#pragma once

#include "EventName.h"
#include "PluginTypes.h"

#include <QJsonObject>

#include <functional>
#include <optional>

// O que o host confere nos eventos de plugin (Manifest::events, PluginHost::publishEvent).
namespace fourclip::PluginEventRules {

inline constexpr int MaxNameLength = EventName::MaxLength;

// Nome do próprio 4clip ("stream.started", "trigger.fired"…): nenhum plugin pode declarar.
// Vem de quem compõe o app (WebhookEvents::isReserved); vazio, nenhum é reservado.
using ReservedName = std::function<bool(const QString &name)>;

// A regra comum de EventName::isValid: "hymn.changed".
bool isValidName(const QString &name);
// O valor vira JSON sem perder nada: texto, número, booleano, nulo, listas e mapas deles.
bool isJsonValue(const QVariant &value);
// Os declarados que servem: nome válido e não reservado, sem repetir, `example` em JSON. Os
// outros saem (e publishEvent com eles devolve false).
QList<plugin::Event> validEvents(const QList<plugin::Event> &events, const ReservedName &reserved);
// `data` pronto para o webhook e a API; nullopt se algum valor não vira JSON.
std::optional<QJsonObject> toJson(const QVariantMap &data);

} // namespace fourclip::PluginEventRules
