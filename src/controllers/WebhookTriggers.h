#pragma once

#include "InputId.h"
#include "Trigger.h"

#include <QString>

namespace fourclip {

// Webhooks como os gatilhos os veem (ação "Enviar webhook"). Implementado pelo
// WebhookController; o TriggerController não conhece rede nem webhook nenhum.
class WebhookTriggers
{
public:
    virtual ~WebhookTriggers() = default;

    // O webhook existe neste computador (o preset pode vir de outra máquina).
    virtual bool hasWebhook(const QString &webhookId) const = 0;
    // Envia "trigger.fired" {input, when} para o webhook, mesmo que ele não assine o evento.
    // false se o webhook não existe ou está pausado.
    virtual bool sendTrigger(const QString &webhookId, InputId input, Trigger::When when) = 0;
};

} // namespace fourclip
