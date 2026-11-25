#pragma once

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QPair>
#include <QUrl>

#include <functional>

class QNetworkAccessManager;

namespace fourclip {

struct WebhookRequest
{
    QByteArray method = QByteArrayLiteral("POST");
    QUrl url;
    QList<QPair<QByteArray, QByteArray>> headers;
    QByteArray body;
    int timeoutMs = 5000;
};

struct WebhookResponse
{
    int statusCode = 0; // 0 = sem resposta HTTP (rede, tempo esgotado)
    qint64 durationMs = 0;
    QByteArray body; // começo da resposta, até WebhookSender::MaxResponseBytes
    bool timedOut = false;
    QString error; // texto do Qt quando não houve resposta; num 3xx, para onde redirecionou

    bool succeeded() const { return !timedOut && statusCode >= 200 && statusCode < 300; }
};

// Envia um pedido HTTP sem bloquear (QNetworkAccessManager na thread do Qt; o vídeo nunca
// espera). Tempo limite por envio, não segue redirecionamento (um 3xx é falha) e guarda só o
// começo da resposta.
class WebhookSender : public QObject
{
    Q_OBJECT

public:
    static constexpr int MaxResponseBytes = 2048;

    explicit WebhookSender(QObject *parent = nullptr);

    using Done = std::function<void(const WebhookResponse &)>;
    // `done` é chamado uma vez, sempre depois de send() voltar.
    void send(const WebhookRequest &request, Done done);

private:
    QNetworkAccessManager *m_network = nullptr;
};

} // namespace fourclip
