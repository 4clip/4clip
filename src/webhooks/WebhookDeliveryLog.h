#pragma once

#include "DeliveryHistory.h"

#include <QDateTime>
#include <QObject>

#include <functional>

namespace fourclip {

class WebhookDeliveryModel;

// Liga o histórico (arquivo) à lista de entregas da tela: toda entrega registrada vai para
// os dois, e o arquivo é gravado quando uma entrega termina.
class WebhookDeliveryLog : public QObject
{
    Q_OBJECT

public:
    WebhookDeliveryLog(const QString &filePath, std::function<QDateTime()> now, QObject *parent = nullptr);

    WebhookDeliveryModel *model() const { return m_model; }
    const DeliveryHistory &history() const { return m_history; }

    void record(const WebhookDelivery &delivery);
    // Troca o webhook mostrado na lista de entregas (vazio = nenhum).
    void show(const QString &webhookId);
    void removeWebhook(const QString &webhookId);
    // A última entrega terminada de cada webhook, para a lista (mais nova primeiro).
    std::optional<WebhookDelivery> lastFinished(const QString &webhookId) const;

private:
    std::function<QDateTime()> m_now;
    DeliveryHistory m_history;
    WebhookDeliveryModel *m_model = nullptr;
};

} // namespace fourclip
