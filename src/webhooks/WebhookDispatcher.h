#pragma once

#include "Webhook.h"
#include "WebhookDelivery.h"

#include <QHash>
#include <QObject>

#include <functional>
#include <optional>

namespace fourclip {

class WebhookScheduler;
class WebhookSender;
struct WebhookResponse;

// Fila de entregas de cada webhook: um envio por vez por webhook (os eventos chegam na ordem),
// tentativas com o intervalo do webhook (10/30/90 s ou 10 s) e no máximo 100 esperando, na fila
// ou por nova tentativa (a mais antiga sai e fica no histórico como descartada). Lê a configuração do webhook na
// hora de cada envio: pausado ou apagado, o que estava na fila é descartado.
class WebhookDispatcher : public QObject
{
    Q_OBJECT

public:
    static constexpr int MaxPending = 100;

    struct Parts
    {
        WebhookSender *sender = nullptr;
        WebhookScheduler *scheduler = nullptr;
        std::function<std::optional<Webhook>(const QString &webhookId)> find;
        std::function<QString(const QString &webhookId)> secret;
        QString fourclipVersion;
    };

    explicit WebhookDispatcher(Parts parts, QObject *parent = nullptr);

    // A entrega já vem com key, deliveryId, evento e corpo prontos.
    void enqueue(WebhookDelivery delivery);
    // Descarta a fila e as tentativas agendadas do webhook (o envio em andamento termina).
    void cancel(const QString &webhookId);
    // Na fila ou esperando nova tentativa.
    int pendingCount(const QString &webhookId) const;

signals:
    // Toda mudança de uma entrega (fila, envio, tentativa, resultado).
    void updated(const fourclip::WebhookDelivery &delivery);
    // Terminou de vez: entregue ou todas as tentativas falharam (descartadas não contam).
    void finished(const fourclip::WebhookDelivery &delivery);

private:
    struct Lane
    {
        QList<WebhookDelivery> queue;
        QList<WebhookDelivery> waiting; // falharam e esperam a próxima tentativa
        bool busy = false;
    };

    void trim(const QString &webhookId);
    void pump(const QString &webhookId);
    void send(WebhookDelivery delivery, const Webhook &hook);
    void onResponse(WebhookDelivery delivery, const WebhookResponse &response);
    void retryLater(WebhookDelivery delivery, const Webhook &hook);
    void resume(const QString &webhookId, const QString &key);
    void finish(WebhookDelivery delivery, WebhookDelivery::State state);
    void drop(WebhookDelivery delivery, const QString &reason);

    Parts m_parts;
    QHash<QString, Lane> m_lanes;
};

} // namespace fourclip
