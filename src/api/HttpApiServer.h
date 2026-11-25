#pragma once

#include "ApiClientToken.h"
#include "ApiFunctions.h"
#include "ApiServer.h"

#include <QCoreApplication>
#include <QObject>
#include <QPointer>

#include <memory>
#include <optional>

class QHttpServer;
class QHttpServerRequest;
class QHttpServerResponse;
class QTcpServer;

namespace fourclip {

class ApiSnapshots;
class ApiState;
class ApiTokenRegistry;

// API HTTP no estilo da do vMix, para Companion, planilhas e automações que só sabem abrir URL:
//   GET /api/v1/function?name=Cut&input=2     → 200 {ok:true} | 400 {ok:false, error}
//   GET /api/v1/state                         → 200 {program, preview, ...}
//   GET /api/v1/snapshot?target=program&w=480 → 200 image/jpeg | 503 (ainda sem quadro) | 404
// Token por "Authorization: Bearer <token>" ou token=<token> (o principal ou um extra); sem ele,
// 401; token sem a permissão da função (ou de Leitura, no state), 403. POST aceita os mesmos
// parâmetros no corpo (formulário); outros métodos, 405. Corpo acima de MaxBodyBytes: o QHttpServer
// fecha a conexão sem resposta (documentado em docs/API.md). Sem cabeçalhos CORS: páginas de
// outros sites não chamam.
class HttpApiServer : public QObject, public ApiServer
{
    Q_OBJECT

public:
    static constexpr int MaxBodyBytes = 64 * 1024;

    struct Parts
    {
        ApiFunctions *functions = nullptr;
        const ApiState *state = nullptr;
        ApiTokenRegistry *tokens = nullptr;
        ApiSnapshots *snapshots = nullptr; // opcional: sem ele, /snapshot responde 404
    };

    explicit HttpApiServer(Parts parts, QObject *parent = nullptr);
    ~HttpApiServer() override;

    ListenOutcome listen(int port) override;
    void close() override;
    bool isListening() const override;
    int port() const override;

private:
    void addRoutes(QHttpServer *server);
    QHttpServerResponse function(const QHttpServerRequest &request);
    QHttpServerResponse state(const QHttpServerRequest &request);
    QHttpServerResponse snapshot(const QHttpServerRequest &request);
    // nullopt se o pedido tem um token com permissão de leitura; senão a recusa (401 ou 403).
    std::optional<QHttpServerResponse> refuseUnlessReadable(const QHttpServerRequest &request);
    // O token do pedido, se confere (e marca o uso); nullopt: 401.
    std::optional<ApiGrant> authorize(const QHttpServerRequest &request);
    static QHttpServerResponse unauthorized();
    static QHttpServerResponse forbidden();
    static QHttpServerResponse methodNotAllowed();
    static QHttpServerResponse notFound();
    static QHttpServerResponse getOnly(); // 405 do /snapshot, que só aceita GET

    Parts m_parts;
    std::unique_ptr<QHttpServer> m_server; // recriado a cada listen: é o jeito de soltar a porta
    QPointer<QTcpServer> m_tcp;
};

} // namespace fourclip
