#pragma once

#include "WebhookDelivery.h"

#include <QAbstractListModel>
#include <QDateTime>
#include <QList>
#include <QtQml/qqmlregistration.h>

#include <functional>

namespace fourclip {

// Entregas recentes do webhook escolhido em Configurações › Webhooks (a mais nova primeiro).
class WebhookDeliveryModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        DeliveryKeyRole = Qt::UserRole + 1, // para App.webhooks.resend(key)
        DeliveryIdRole, // "dlv_…" (o mesmo num reenvio)
        EventRole,
        WhenRole, // "10:42:18" hoje, "Ontem 20:14"… (WebhookTimes::deliveryWhen)
        CodeRole, // 0 = sem resposta HTTP
        DurationMsRole,
        AttemptsRole,
        StateRole, // papel "deliveryState": "pending" | "retrying" | "delivered" | "failed" | "dropped"
        SucceededRole,
        KindRole, // "event" | "test" | "redelivery"
        HeadersRole, // "POST https://…\nContent-Type: …" (segredos mascarados)
        BodyRole, // o corpo exato que foi enviado
        ResponseRole, // começo da resposta do servidor
        ErrorRole, // falha de rede, vazio se houve resposta
        TimedOutRole,
        ResendableRole, // WebhookDelivery::canResend (terminada e com corpo)
    };

    explicit WebhookDeliveryModel(std::function<QDateTime()> now, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_deliveries.size()); }
    QString webhookId() const { return m_webhookId; }

    // Mostra as entregas de outro webhook (troca de seleção).
    void show(const QString &webhookId, const QList<WebhookDelivery> &deliveries);
    // Entrega nova ou atualizada do webhook mostrado (as de outros são ignoradas).
    void put(const WebhookDelivery &delivery, int limit);
    void refreshTimes();

signals:
    void countChanged();

private:
    static QString headerText(const WebhookDelivery &delivery);
    static QString kindName(WebhookDelivery::Kind kind);
    void insert(const WebhookDelivery &delivery, int limit);

    std::function<QDateTime()> m_now;
    QString m_webhookId;
    QList<WebhookDelivery> m_deliveries;
};

} // namespace fourclip
