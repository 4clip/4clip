#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QJsonObject>
#include <QString>

namespace fourclip {

// O corpo de toda entrega de webhook e a assinatura dele (formato em docs/WEBHOOKS.md):
// {"id":"dlv_…","event":"…","timestamp":"2026-11-15T10:42:18-03:00","project":"…",
//  "fourclip_version":"…","data":{…}}
struct WebhookEnvelope
{
    QString deliveryId;
    QString event;
    QDateTime timestamp;
    QString project;
    QString fourclipVersion;
    QJsonObject data;

    // JSON com 2 espaços de recuo, chaves de fora nesta ordem. É exatamente o que vai na
    // rede e o que a assinatura cobre.
    QByteArray body() const;

    // "dlv_" + 12 caracteres hexadecimais aleatórios.
    static QString newDeliveryId();
    // ISO 8601 com o fuso local ("2026-11-15T10:42:18-03:00").
    static QString formatTimestamp(const QDateTime &when);
    // "sha256=" + HMAC-SHA256 do corpo com o segredo, em hexadecimal minúsculo.
    static QString signature(const QByteArray &body, const QString &secret);
};

} // namespace fourclip
