#pragma once

#include "RequestLane.h"
#include "S3Config.h"
#include "SigV4Signer.h"

#include <QHash>
#include <QObject>
#include <QPointer>

#include <functional>

class QNetworkAccessManager;
class QNetworkReply;

namespace fourclip {

class BandwidthLimiter;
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
    RequestLane lane = RequestLane::Transfer;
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
// do Qt). Sem regra de multipart: isso é do S3Destination. O corpo dos pedidos de Transfer sai
// no ritmo do limite de banda (PacedBody). Se o servidor recusa a hora da assinatura
// (RequestTimeTooSkewed), a diferença para a hora dele (cabeçalho Date) vale nos próximos.
class S3Client : public QObject
{
    Q_OBJECT

public:
    // Sem dado novo nesse tempo, o pedido cai (parte grande em rede lenta continua valendo).
    static constexpr int TransferTimeoutMs = 60000;

    using Done = std::function<void(const S3Response &)>;

    struct Dependencies
    {
        QNetworkAccessManager *network = nullptr;
        CloudClock *clock = nullptr;
        BandwidthLimiter *limiter = nullptr; // vazio: sem limite
    };

    explicit S3Client(const Dependencies &dependencies, QObject *parent = nullptr);
    ~S3Client() override;

    void setConfig(const S3Config &config) { m_config = config; }
    const S3Config &config() const { return m_config; }

    // `done` é chamado uma vez, sempre depois de send() voltar.
    void send(const S3Call &call, Done done);
    // Aborta os pedidos de Transfer em andamento: o `done` deles chega depois, com
    // cancelled = true. Os de Control continuam.
    void cancel();

    QUrl urlFor(const S3Call &call) const;

private:
    QNetworkReply *start(const S3Call &call);
    HttpHeaders signedHeaders(const S3Call &call, const QUrl &url) const;
    void followServerClock(const S3Response &response);

    QNetworkAccessManager *m_network = nullptr;
    CloudClock *m_clock = nullptr;
    BandwidthLimiter *m_limiter = nullptr;
    S3Config m_config;
    QList<QPointer<QNetworkReply>> m_pending;
    QList<QPointer<QNetworkReply>> m_transfers; // os que cancel() derruba
    qint64 m_skewMs = 0; // hora do servidor menos a deste computador
};

} // namespace fourclip
