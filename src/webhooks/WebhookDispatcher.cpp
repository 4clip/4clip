#include "WebhookDispatcher.h"

#include "Logging.h"
#include "WebhookRequests.h"
#include "WebhookScheduler.h"
#include "WebhookSender.h"

#include <QPointer>

#include <algorithm>

#include <utility>

namespace fourclip {

namespace {

constexpr int MillisecondsPerSecond = 1000;

struct Position
{
    QList<WebhookDelivery> *list = nullptr;
    qsizetype index = -1;
};

// A entrega com o evento mais antigo das duas listas (empate: a que espera nova tentativa).
// Chamada só com ao menos uma das listas não vazia.
Position oldestOf(QList<WebhookDelivery> &waiting, QList<WebhookDelivery> &queue)
{
    const auto byTime = [](const WebhookDelivery &a, const WebhookDelivery &b) { return a.createdAt < b.createdAt; };
    const auto inWaiting = std::min_element(waiting.begin(), waiting.end(), byTime);
    const auto inQueue = std::min_element(queue.begin(), queue.end(), byTime);
    if (inQueue == queue.end() || (inWaiting != waiting.end() && !byTime(*inQueue, *inWaiting)))
        return {&waiting, inWaiting - waiting.begin()};
    return {&queue, inQueue - queue.begin()};
}

} // namespace

WebhookDispatcher::WebhookDispatcher(Parts parts, QObject *parent)
    : QObject(parent)
    , m_parts(std::move(parts))
{
    Q_ASSERT(m_parts.sender && m_parts.scheduler && m_parts.find && m_parts.secret);
}

void WebhookDispatcher::enqueue(WebhookDelivery delivery)
{
    delivery.state = WebhookDelivery::State::Pending;
    m_lanes[delivery.webhookId].queue.append(delivery);
    emit updated(delivery);
    trim(delivery.webhookId);
    pump(delivery.webhookId);
}

void WebhookDispatcher::cancel(const QString &webhookId)
{
    auto found = m_lanes.find(webhookId);
    if (found == m_lanes.end())
        return;
    const QList<WebhookDelivery> dropped = found->queue + found->waiting;
    found->queue.clear();
    found->waiting.clear();
    for (const WebhookDelivery &delivery : dropped)
        drop(delivery, tr("Webhook pausado ou apagado antes do envio"));
}

int WebhookDispatcher::pendingCount(const QString &webhookId) const
{
    const Lane lane = m_lanes.value(webhookId);
    return int(lane.queue.size() + lane.waiting.size());
}

// Na fila e esperando nova tentativa contam juntas: com o servidor recusando na hora, quase
// tudo fica em `waiting`. Acima do limite sai a mais antiga (pela hora do evento) das duas.
void WebhookDispatcher::trim(const QString &webhookId)
{
    Lane &lane = m_lanes[webhookId];
    while (lane.queue.size() + lane.waiting.size() > MaxPending) {
        const Position oldest = oldestOf(lane.waiting, lane.queue);
        qCWarning(lcWebhooks) << "Fila do webhook" << webhookId << "cheia; a entrega mais antiga saiu";
        drop(oldest.list->takeAt(oldest.index), tr("Fila cheia: entrega descartada"));
    }
}

void WebhookDispatcher::pump(const QString &webhookId)
{
    Lane &lane = m_lanes[webhookId];
    if (lane.busy || lane.queue.isEmpty())
        return;
    const std::optional<Webhook> hook = m_parts.find(webhookId);
    if (!hook || !hook->active) {
        cancel(webhookId);
        return;
    }
    send(lane.queue.takeFirst(), *hook);
}

void WebhookDispatcher::send(WebhookDelivery delivery, const Webhook &hook)
{
    const QString secret = m_parts.secret(hook.id);
    if (secret.isEmpty()) {
        delivery.error = tr("Segredo de assinatura indisponível no cofre do sistema");
        finish(delivery, WebhookDelivery::State::Failed);
        pump(hook.id);
        return;
    }
    ++delivery.attempts;
    const WebhookRequests::Built built = WebhookRequests::build(hook, secret, delivery, m_parts.fourclipVersion);
    delivery.method = hook.methodName();
    delivery.url = built.shownUrl;
    delivery.headers = built.shownHeaders;
    m_lanes[hook.id].busy = true;
    emit updated(delivery);
    QPointer<WebhookDispatcher> self(this);
    m_parts.sender->send(built.request, [self, delivery](const WebhookResponse &response) {
        if (self)
            self->onResponse(delivery, response);
    });
}

void WebhookDispatcher::onResponse(WebhookDelivery delivery, const WebhookResponse &response)
{
    m_lanes[delivery.webhookId].busy = false;
    delivery.statusCode = response.statusCode;
    delivery.durationMs = response.durationMs;
    delivery.timedOut = response.timedOut;
    delivery.response = QString::fromUtf8(response.body);
    delivery.error = response.error;
    const std::optional<Webhook> hook = m_parts.find(delivery.webhookId);
    if (response.succeeded())
        finish(delivery, WebhookDelivery::State::Delivered);
    else if (hook && hook->active && delivery.attempts < hook->retries)
        retryLater(delivery, *hook);
    else
        finish(delivery, WebhookDelivery::State::Failed);
    pump(delivery.webhookId);
}

void WebhookDispatcher::retryLater(WebhookDelivery delivery, const Webhook &hook)
{
    delivery.state = WebhookDelivery::State::Retrying;
    m_lanes[hook.id].waiting.append(delivery);
    emit updated(delivery);
    trim(hook.id);
    const int delayMs = hook.retryDelaySeconds(delivery.attempts) * MillisecondsPerSecond;
    qCInfo(lcWebhooks) << "Webhook" << hook.id << "falhou; nova tentativa em" << delayMs / MillisecondsPerSecond << "s";
    m_parts.scheduler->schedule(delayMs, this, [this, id = hook.id, key = delivery.key] { resume(id, key); });
}

// A tentativa volta para a frente da fila (o total não muda: sai de `waiting`). Se o webhook foi
// pausado nesse meio tempo ou a entrega saiu por fila cheia, ela não está mais em `waiting`.
void WebhookDispatcher::resume(const QString &webhookId, const QString &key)
{
    Lane &lane = m_lanes[webhookId];
    for (qsizetype i = 0; i < lane.waiting.size(); ++i) {
        if (lane.waiting.at(i).key == key) {
            lane.queue.prepend(lane.waiting.takeAt(i));
            pump(webhookId);
            return;
        }
    }
}

void WebhookDispatcher::finish(WebhookDelivery delivery, WebhookDelivery::State state)
{
    delivery.state = state;
    emit updated(delivery);
    emit finished(delivery);
}

void WebhookDispatcher::drop(WebhookDelivery delivery, const QString &reason)
{
    delivery.state = WebhookDelivery::State::Dropped;
    delivery.error = reason;
    emit updated(delivery);
}

} // namespace fourclip
