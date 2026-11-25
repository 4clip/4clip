#include "DeliveryHistory.h"

#include "Logging.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>

#include <algorithm>
#include <utility>

namespace fourclip {

namespace {

constexpr int FileVersion = 1;
const QString VersionKey = QStringLiteral("version");
const QString DeliveriesKey = QStringLiteral("deliveries");

} // namespace

DeliveryHistory::DeliveryHistory(QString filePath)
    : m_filePath(std::move(filePath))
{ }

void DeliveryHistory::load(const QDateTime &now)
{
    m_byWebhook.clear();
    QFile file(m_filePath);
    if (m_filePath.isEmpty() || !file.open(QIODevice::ReadOnly))
        return;
    const QJsonArray list = QJsonDocument::fromJson(file.readAll()).object().value(DeliveriesKey).toArray();
    for (const QJsonValue &value : list) {
        if (const auto delivery = WebhookDelivery::fromJson(value.toObject()))
            m_byWebhook[delivery->webhookId].append(*delivery);
    }
    for (QList<WebhookDelivery> &deliveries : m_byWebhook) {
        std::stable_sort(deliveries.begin(), deliveries.end(),
            [](const WebhookDelivery &a, const WebhookDelivery &b) { return a.createdAt > b.createdAt; });
        if (deliveries.size() > MaxPerWebhook)
            deliveries.resize(MaxPerWebhook);
    }
    prune(now);
}

bool DeliveryHistory::save() const
{
    if (m_filePath.isEmpty())
        return true;
    QJsonArray list;
    for (const QList<WebhookDelivery> &deliveries : m_byWebhook) {
        for (const WebhookDelivery &delivery : deliveries)
            list.append(delivery.toJson());
    }
    QDir().mkpath(QFileInfo(m_filePath).absolutePath());
    QSaveFile file(m_filePath);
    const QJsonObject root {{VersionKey, FileVersion}, {DeliveriesKey, list}};
    const bool ok = file.open(QIODevice::WriteOnly)
        && file.write(QJsonDocument(root).toJson(QJsonDocument::Compact)) >= 0 && file.commit();
    if (!ok)
        qCWarning(lcWebhooks) << "Não foi possível gravar o histórico de webhooks em" << m_filePath;
    return ok;
}

void DeliveryHistory::put(const WebhookDelivery &delivery)
{
    QList<WebhookDelivery> &deliveries = m_byWebhook[delivery.webhookId];
    for (WebhookDelivery &existing : deliveries) {
        if (existing.key == delivery.key) {
            existing = delivery;
            return;
        }
    }
    const qsizetype row = rowFor(deliveries, delivery.createdAt, MaxPerWebhook);
    if (row < 0)
        return;
    deliveries.insert(row, delivery);
    if (deliveries.size() > MaxPerWebhook)
        deliveries.removeLast();
}

qsizetype DeliveryHistory::rowFor(const QList<WebhookDelivery> &newestFirst, const QDateTime &createdAt, int limit)
{
    const auto row = std::find_if(newestFirst.cbegin(), newestFirst.cend(),
        [&createdAt](const WebhookDelivery &existing) { return existing.createdAt <= createdAt; });
    const qsizetype index = row - newestFirst.cbegin();
    return index < limit ? index : -1;
}

const WebhookDelivery *DeliveryHistory::find(const QString &key) const
{
    for (const QList<WebhookDelivery> &deliveries : m_byWebhook) {
        for (const WebhookDelivery &delivery : deliveries) {
            if (delivery.key == key)
                return &delivery;
        }
    }
    return nullptr;
}

void DeliveryHistory::removeWebhook(const QString &webhookId)
{
    m_byWebhook.remove(webhookId);
}

bool DeliveryHistory::prune(const QDateTime &now)
{
    const QDateTime limit = now.addDays(-RetentionDays);
    qsizetype removed = 0;
    for (QList<WebhookDelivery> &deliveries : m_byWebhook)
        removed += deliveries.removeIf([&limit](const WebhookDelivery &d) { return d.createdAt < limit; });
    return removed > 0;
}

} // namespace fourclip
