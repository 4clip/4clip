#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QPair>
#include <QString>

#include <optional>

namespace fourclip {

// Uma entrega de webhook no histórico (Configurações › Webhooks › Entregas recentes).
// Guarda o que foi enviado e o que voltou, sem nenhum segredo: a assinatura e os valores
// dos cabeçalhos extras aparecem mascarados.
struct WebhookDelivery
{
    enum class State {
        Pending, // na fila ou sendo enviada
        Retrying, // falhou e espera a próxima tentativa
        Delivered, // resposta 2xx
        Failed, // todas as tentativas falharam
        Dropped, // saiu da fila cheia ou o webhook foi pausado/apagado antes de enviar
    };

    enum class Kind {
        Event, // evento do catálogo ou de gatilho
        Test, // "Enviar teste" (não conta para a pausa automática)
        Redelivery, // "Reenviar": mesmo corpo de uma entrega anterior
    };

    QString key; // único no histórico (um reenvio tem o mesmo deliveryId e outra key)
    QString webhookId;
    QString deliveryId; // "dlv_…": vai no corpo e no X-4clip-Delivery
    QString event;
    Kind kind = Kind::Event;
    QDateTime createdAt;
    State state = State::Pending;
    int attempts = 0; // tentativas feitas até agora
    int statusCode = 0; // da última tentativa; 0 = sem resposta HTTP
    qint64 durationMs = 0;
    bool timedOut = false;
    QString method;
    QString url;
    QList<QPair<QString, QString>> headers; // enviados, já mascarados
    QByteArray body;
    QString response; // começo da resposta (até WebhookSender::MaxResponseBytes)
    QString error; // falha de rede (texto do Qt), vazio se houve resposta

    bool isFinal() const { return state == State::Delivered || state == State::Failed || state == State::Dropped; }
    bool succeeded() const { return state == State::Delivered; }
    // Reenviar: só depois de terminar (na fila ou esperando nova tentativa ela ainda vai sair,
    // com o mesmo X-4clip-Delivery) e com o corpo guardado.
    bool canResend() const { return isFinal() && !body.isEmpty(); }

    QJsonObject toJson() const;
    // nullopt se faltar o essencial (key, webhookId, data).
    static std::optional<WebhookDelivery> fromJson(const QJsonObject &json);
    static QString newKey();
    static QString stateName(State state); // "pending", "retrying", "delivered", "failed", "dropped"
};

} // namespace fourclip
