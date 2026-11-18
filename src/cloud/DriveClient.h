#pragma once

#include "AccessTokenSource.h"

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPair>
#include <QPointer>
#include <QUrl>

#include <functional>

class QNetworkAccessManager;
class QNetworkReply;

namespace take {

// Um pedido à API do Google Drive (metadados ou envio).
struct DriveCall
{
    QByteArray method = QByteArrayLiteral("GET");
    QUrl url;
    QList<QPair<QByteArray, QByteArray>> headers;
    QByteArray body;
};

struct DriveResponse
{
    int status = 0; // 0 = sem resposta HTTP
    QByteArray body;
    QHash<QByteArray, QByteArray> headers; // nomes em minúsculas
    QString networkError;
    bool cancelled = false;
    AccessToken token; // falha ao conseguir o token (o pedido nem saiu)

    bool ok() const { return status >= 200 && status < 300; }
    bool hasTokenFailure() const { return token.status != CloudResult::Status::Ok; }
    QJsonObject json() const;
    // "reason" do primeiro erro da resposta (rateLimitExceeded, storageQuotaExceeded…).
    QString errorReason() const;
    QString errorMessage() const;
};

// Pedidos autenticados (Bearer) ao Google Drive pelo QNetworkAccessManager recebido. Um 401
// renova o token e repete o pedido uma vez. Sem regra de envio: isso é do DriveDestination.
class DriveClient : public QObject
{
    Q_OBJECT

public:
    static constexpr int TransferTimeoutMs = 60000;

    using Done = std::function<void(const DriveResponse &)>;

    DriveClient(QNetworkAccessManager *network, AccessTokenSource *tokens, QObject *parent = nullptr);
    ~DriveClient() override;

    // `done` é chamado uma vez, sempre depois de send() voltar.
    void send(const DriveCall &call, Done done);
    // Aborta os pedidos em andamento: o `done` deles chega depois, com cancelled = true.
    void cancel();

private:
    enum class OnUnauthorized { RenewAndRepeat, Answer };

    void requestToken(const DriveCall &call, OnUnauthorized onUnauthorized, Done done);
    void sendWithToken(const DriveCall &call, const QString &token, OnUnauthorized onUnauthorized, Done done);
    void answerLater(Done done, DriveResponse response);

    QNetworkAccessManager *m_network = nullptr;
    AccessTokenSource *m_tokens = nullptr;
    QList<QPointer<QNetworkReply>> m_pending;
    quint64 m_generation = 0; // cancel() invalida quem ainda espera o token
};

} // namespace take
