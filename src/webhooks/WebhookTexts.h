#pragma once

#include "Webhook.h"

#include <QString>

namespace fourclip {

struct WebhookDelivery;

// Textos traduzidos que o WebhookController entrega à tela (gerados na hora, no idioma atual).
namespace WebhookTexts {

// Motivo para o operador; vazio para Problem::None.
QString problem(Webhook::Problem problem);
// "Recebido: 200 OK em 142 ms", "Sem resposta em 5 s", "O servidor respondeu 500 em 2,1 s"…
QString result(const WebhookDelivery &delivery, int timeoutSeconds);

} // namespace WebhookTexts
} // namespace fourclip
