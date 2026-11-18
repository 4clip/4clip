#pragma once

#include "WebhookDelivery.h"

#include <QObject>

namespace take {

class WebhookSender;
struct Webhook;

// "Enviar teste": uma tentativa, fora da fila e da pausa automática. Serve para um webhook
// pausado e para o rascunho do diálogo (antes de existir).
class WebhookTester : public QObject
{
    Q_OBJECT

public:
    WebhookTester(WebhookSender *sender, QString takeVersion, QObject *parent = nullptr);

    // `delivery` já vem com key, deliveryId, evento e corpo.
    void send(const Webhook &hook, const QString &secret, WebhookDelivery delivery);

signals:
    void started(const take::WebhookDelivery &delivery);
    // `message`: o resultado para o operador ("Recebido: 200 em 142 ms").
    void finished(const take::WebhookDelivery &delivery, const QString &message);

private:
    WebhookSender *m_sender = nullptr;
    QString m_takeVersion;
};

} // namespace take
