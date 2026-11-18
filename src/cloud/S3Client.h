#pragma once

#include "S3Config.h"
#include "SigV4Signer.h"

#include <QHash>
#include <QObject>
#include <QPointer>

#include <functional>

class QNetworkAccessManager;
class QNetworkReply;

namespace take {

class CloudClock;

// Um pedido ao S3: objeto (`key`; vazio = o balde), parâmetros da query e corpo.
struct S3Call
{
    QByteArray method = QByteArrayLiteral("GET");
    QString key;
    QList<QPair<QString, QString>> query; // valor vazio vira "nome=" (ex.: ?uploads)
    HttpHeaders headers;                  // além dos que a assinatura acrescenta
    QByteArray body;
    QByteArray payloadHash;               // vazio: SHA-256 do corpo, calculado aqui
};

struct S3Response
{
    int status = 0; // 0 = sem resposta HTTP
    QByteArray body;
    QHash<QByteArray, QByteArray> headers; // nomes em minúsculas
    QString networkError;
    bool cancelled = false;

    bool ok() const { return status >= 200 && status < 300; }
    // Rede, tempo esgotado, 5xx, 429 (devagar) e 408: passa sozinho.
    bool isTransient() const;
};

// Pedidos assinados (SigV4) ao S3 pelo QNetworkAccessManager recebido (assíncrono, na thread
// do Qt). Sem regra de multipart: isso é do S3Destination.
class S3Client : public QObject
{
    Q_OBJECT

public:
    // Sem dado novo nesse tempo, o pedido cai (parte grande em rede lenta continua valendo).
    static constexpr int TransferTimeoutMs = 60000;

    using Done = std::function<void(const S3Response &)>;

    S3Client(QNetworkAccessManager *network, CloudClock *clock, QObject *parent = nullptr);
    ~S3Client() override;

    void setConfig(const S3Config &config) { m_config = config; }
    const S3Config &config() const { return m_config; }

    // `done` é chamado uma vez, sempre depois de send() voltar.
    void send(const S3Call &call, Done done);
    // Aborta os pedidos em andamento: o `done` deles chega depois, com cancelled = true.
    void cancel();

    QUrl urlFor(const S3Call &call) const;

private:
    HttpHeaders signedHeaders(const S3Call &call, const QUrl &url) const;

    QNetworkAccessManager *m_network = nullptr;
    CloudClock *m_clock = nullptr;
    S3Config m_config;
    QList<QPointer<QNetworkReply>> m_pending;
};

} // namespace take
