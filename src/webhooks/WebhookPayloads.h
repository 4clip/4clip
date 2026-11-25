#pragma once

#include "InputId.h"

#include <QJsonObject>
#include <QJsonValue>

namespace fourclip {

class InputModel;

// Pedaços comuns dos `data` dos eventos de webhook.
namespace WebhookPayloads {

// {id, number, name, type}; null se o input não existe.
QJsonValue input(const InputModel &inputs, InputId id);
// O id de {id, …} (ou NoInput para null).
InputId idOf(const QJsonValue &input);
// Troca a chave "kind" (formato da API) por "type" (formato dos webhooks).
QJsonObject fromApiInput(const QJsonObject &apiInput);

} // namespace WebhookPayloads
} // namespace fourclip
