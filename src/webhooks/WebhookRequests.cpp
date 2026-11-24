#include "WebhookRequests.h"

#include "Webhook.h"
#include "WebhookDelivery.h"
#include "WebhookEnvelope.h"

namespace airo::WebhookRequests {

namespace {

constexpr int MillisecondsPerSecond = 1000;
const QString Mask = QString(8, QChar(0x2022)); // ••••••••

void add(Built &built, const QString &name, const QString &value, const QString &shown)
{
    built.request.headers.append({name.toLatin1(), value.toUtf8()});
    built.shownHeaders.append({name, shown});
}

QString shownUrl(const QUrl &url)
{
    const QString base = url.toString(QUrl::RemoveUserInfo | QUrl::RemoveQuery | QUrl::RemoveFragment);
    return url.hasQuery() ? base + QStringLiteral("?") + Mask : base;
}

} // namespace

Built build(const Webhook &hook, const QString &secret, const WebhookDelivery &delivery, const QString &airoVersion)
{
    Built built;
    built.request.method = hook.methodName().toLatin1();
    built.request.url = QUrl(hook.url);
    built.shownUrl = shownUrl(built.request.url);
    built.request.body = delivery.body;
    built.request.timeoutMs = hook.timeoutSeconds * MillisecondsPerSecond;
    const QString userAgent = airoVersion.isEmpty() ? QStringLiteral("Airo") : QStringLiteral("Airo/") + airoVersion;
    const QString signature = WebhookEnvelope::signature(delivery.body, secret);
    add(built, QStringLiteral("Content-Type"), QStringLiteral("application/json"), QStringLiteral("application/json"));
    add(built, QStringLiteral("User-Agent"), userAgent, userAgent);
    add(built, QStringLiteral("X-Airo-Event"), delivery.event, delivery.event);
    add(built, QStringLiteral("X-Airo-Delivery"), delivery.deliveryId, delivery.deliveryId);
    add(built, QStringLiteral("X-Airo-Signature"), signature, QStringLiteral("sha256=") + Mask);
    for (const WebhookHeader &header : hook.headers)
        add(built, header.name, header.value, Mask);
    return built;
}

} // namespace airo::WebhookRequests
