#include "WebhookDeliveryModel.h"

#include "DeliveryHistory.h"
#include "WebhookTimes.h"

#include <utility>

namespace fourclip {

WebhookDeliveryModel::WebhookDeliveryModel(std::function<QDateTime()> now, QObject *parent)
    : QAbstractListModel(parent)
    , m_now(std::move(now))
{
    Q_ASSERT(m_now);
}

int WebhookDeliveryModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant WebhookDeliveryModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    const WebhookDelivery &delivery = m_deliveries.at(index.row());
    switch (role) {
    case DeliveryKeyRole: return delivery.key;
    case DeliveryIdRole: return delivery.deliveryId;
    case EventRole: return delivery.event;
    case WhenRole: return WebhookTimes::deliveryWhen(delivery.createdAt, m_now());
    case CodeRole: return delivery.statusCode;
    case DurationMsRole: return delivery.durationMs;
    case AttemptsRole: return delivery.attempts;
    case StateRole: return WebhookDelivery::stateName(delivery.state);
    case SucceededRole: return delivery.succeeded();
    case KindRole: return kindName(delivery.kind);
    case HeadersRole: return headerText(delivery);
    case BodyRole: return QString::fromUtf8(delivery.body);
    case ResponseRole: return delivery.response;
    case ErrorRole: return delivery.error;
    case TimedOutRole: return delivery.timedOut;
    case ResendableRole: return delivery.canResend();
    default: return {};
    }
}

QHash<int, QByteArray> WebhookDeliveryModel::roleNames() const
{
    return {
        {DeliveryKeyRole, "deliveryKey"},
        {DeliveryIdRole, "deliveryId"},
        {EventRole, "event"},
        {WhenRole, "when"},
        {CodeRole, "code"},
        {DurationMsRole, "durationMs"},
        {AttemptsRole, "attempts"},
        {StateRole, "deliveryState"}, // "state" já existe no Item do QML
        {SucceededRole, "succeeded"},
        {KindRole, "kind"},
        {HeadersRole, "headers"},
        {BodyRole, "body"},
        {ResponseRole, "response"},
        {ErrorRole, "error"},
        {TimedOutRole, "timedOut"},
        {ResendableRole, "resendable"},
    };
}

void WebhookDeliveryModel::show(const QString &webhookId, const QList<WebhookDelivery> &deliveries)
{
    beginResetModel();
    m_webhookId = webhookId;
    m_deliveries = deliveries;
    endResetModel();
    emit countChanged();
}

void WebhookDeliveryModel::put(const WebhookDelivery &delivery, int limit)
{
    if (delivery.webhookId != m_webhookId)
        return;
    for (int row = 0; row < count(); ++row) {
        if (m_deliveries.at(row).key != delivery.key)
            continue;
        m_deliveries[row] = delivery;
        // O horário e o tipo não mudam numa nova tentativa; o resto pode mudar.
        emit dataChanged(index(row), index(row),
            {CodeRole, DurationMsRole, AttemptsRole, StateRole, SucceededRole, HeadersRole, ResponseRole, ErrorRole,
                TimedOutRole, ResendableRole});
        return;
    }
    insert(delivery, limit);
}

void WebhookDeliveryModel::refreshTimes()
{
    if (!m_deliveries.isEmpty())
        emit dataChanged(index(0), index(count() - 1), {WhenRole});
}

// Na posição pela hora do evento, como no DeliveryHistory: uma entrega antiga que já tinha
// saído da lista não volta para o topo.
void WebhookDeliveryModel::insert(const WebhookDelivery &delivery, int limit)
{
    const qsizetype row = DeliveryHistory::rowFor(m_deliveries, delivery.createdAt, limit);
    if (row < 0)
        return;
    beginInsertRows({}, int(row), int(row));
    m_deliveries.insert(row, delivery);
    endInsertRows();
    if (count() > limit) {
        beginRemoveRows({}, count() - 1, count() - 1);
        m_deliveries.removeLast();
        endRemoveRows();
    }
    emit countChanged();
}

QString WebhookDeliveryModel::headerText(const WebhookDelivery &delivery)
{
    QStringList lines {QStringLiteral("%1 %2").arg(delivery.method, delivery.url)};
    for (const auto &[name, value] : delivery.headers)
        lines.append(QStringLiteral("%1: %2").arg(name, value));
    return lines.join(QLatin1Char('\n'));
}

QString WebhookDeliveryModel::kindName(WebhookDelivery::Kind kind)
{
    switch (kind) {
    case WebhookDelivery::Kind::Test: return QStringLiteral("test");
    case WebhookDelivery::Kind::Redelivery: return QStringLiteral("redelivery");
    case WebhookDelivery::Kind::Event: break;
    }
    return QStringLiteral("event");
}

} // namespace fourclip
