#pragma once

#include "WebhookSender.h"

#include <QList>
#include <QPair>
#include <QString>

namespace fourclip {

struct Webhook;
struct WebhookDelivery;

// Monta o pedido HTTP de uma entrega: método, URL, corpo e os cabeçalhos
// Content-Type, User-Agent ("4clip/<versão>"), X-4clip-Event, X-4clip-Delivery, X-4clip-Signature
// e os extras do operador.
namespace WebhookRequests {

struct Built
{
    WebhookRequest request;
    // Os mesmos cabeçalhos para o histórico, com a assinatura e os extras mascarados.
    QList<QPair<QString, QString>> shownHeaders;
    // A URL para o histórico: sem usuário e senha, e com a query mascarada (muitos serviços
    // põem o token ali).
    QString shownUrl;
};

Built build(const Webhook &hook, const QString &secret, const WebhookDelivery &delivery, const QString &fourclipVersion);

} // namespace WebhookRequests
} // namespace fourclip
