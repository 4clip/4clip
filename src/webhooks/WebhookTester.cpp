#include "WebhookTester.h"

#include "Webhook.h"
#include "WebhookRequests.h"
#include "WebhookSender.h"
#include "WebhookTexts.h"

#include <QPointer>

#include <utility>

namespace fourclip {

namespace {

void apply(WebhookDelivery &delivery, const WebhookResponse &response)
{
    delivery.statusCode = response.statusCode;
    delivery.durationMs = response.durationMs;
    delivery.timedOut = response.timedOut;
    delivery.response = QString::fromUtf8(response.body);
    delivery.error = response.error;
    delivery.state = response.succeeded() ? WebhookDelivery::State::Delivered : WebhookDelivery::State::Failed;
}

} // namespace

WebhookTester::WebhookTester(WebhookSender *sender, QString fourclipVersion, QObject *parent)
    : QObject(parent)
    , m_sender(sender)
    , m_fourclipVersion(std::move(fourclipVersion))
{
    Q_ASSERT(sender);
}

void WebhookTester::send(const Webhook &hook, const QString &secret, WebhookDelivery delivery)
{
    if (secret.isEmpty()) {
        delivery.state = WebhookDelivery::State::Failed;
        delivery.error = tr("Segredo de assinatura indisponível no cofre do sistema");
        emit finished(delivery, delivery.error);
        return;
    }
    const WebhookRequests::Built built = WebhookRequests::build(hook, secret, delivery, m_fourclipVersion);
    delivery.attempts = 1;
    delivery.method = hook.methodName();
    delivery.url = built.shownUrl;
    delivery.headers = built.shownHeaders;
    emit started(delivery);
    QPointer<WebhookTester> self(this);
    const int timeout = hook.timeoutSeconds;
    m_sender->send(built.request, [self, delivery, timeout](const WebhookResponse &response) mutable {
        if (!self)
            return;
        apply(delivery, response);
        emit self->finished(delivery, WebhookTexts::result(delivery, timeout));
    });
}

} // namespace fourclip
