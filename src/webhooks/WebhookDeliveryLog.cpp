#include "WebhookDeliveryLog.h"

#include "WebhookDeliveryModel.h"

#include <utility>

namespace fourclip {

WebhookDeliveryLog::WebhookDeliveryLog(const QString &filePath, std::function<QDateTime()> now, QObject *parent)
    : QObject(parent)
    , m_now(std::move(now))
    , m_history(filePath)
    , m_model(new WebhookDeliveryModel(m_now, this))
{
    m_history.load(m_now());
}

void WebhookDeliveryLog::record(const WebhookDelivery &delivery)
{
    m_history.put(delivery);
    m_model->put(delivery, DeliveryHistory::MaxPerWebhook);
    if (!delivery.isFinal())
        return;
    m_history.prune(m_now());
    m_history.save();
}

void WebhookDeliveryLog::show(const QString &webhookId)
{
    m_model->show(webhookId, m_history.of(webhookId));
}

void WebhookDeliveryLog::removeWebhook(const QString &webhookId)
{
    m_history.removeWebhook(webhookId);
    m_history.save();
    if (m_model->webhookId() == webhookId)
        show({});
}

std::optional<WebhookDelivery> WebhookDeliveryLog::lastFinished(const QString &webhookId) const
{
    for (const WebhookDelivery &delivery : m_history.of(webhookId)) {
        if (delivery.isFinal() && delivery.state != WebhookDelivery::State::Dropped)
            return delivery;
    }
    return std::nullopt;
}

} // namespace fourclip
