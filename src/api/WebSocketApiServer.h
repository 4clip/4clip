#pragma once

#include "ApiClientInfo.h"
#include "ApiClientToken.h"
#include "ApiPairing.h"
#include "ApiProtocol.h"
#include "ApiServer.h"

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QTcpServer>
#include <QTimer>
#include <QWebSocketServer>

class QWebSocket;

namespace fourclip {

class ApiState;
class ApiTokenRegistry;

// Servidor WebSocket da API (sem TLS: rede local). O primeiro pedido tem que ser um hello com um
// token válido (o principal ou um extra) em até 5 s; antes dele, só o pair do app mobile
// (ApiPairing). Depois o ApiProtocol responde com as permissões do token naquele momento, e os
// eventos do ApiState chegam aos autenticados com permissão de leitura. Abre a porta por um
// QTcpServer próprio para saber quando ela está ocupada.
//
// Defesas para a rede da igreja, onde qualquer aparelho alcança a porta: antes do hello o frame
// e a mensagem são limitados a MaxHelloBytes, e só MaxPendingClients esperam o hello (o mais
// antigo sai quando chega outro), para que estranhos não ocupem as vagas dos MaxClients
// autenticados. Conexão que o servidor fechou não executa mais nada nem recebe eventos. Um ping
// a cada PingIntervalMs derruba quem sumiu sem fechar (Wi-Fi, bateria).
class WebSocketApiServer : public QObject, public ApiServer
{
    Q_OBJECT

public:
    static constexpr int MaxClients = 32;        // autenticados
    static constexpr int MaxPendingClients = 8;  // esperando o hello
    static constexpr int MaxMessageBytes = 64 * 1024;
    static constexpr int MaxHelloBytes = 4 * 1024;
    static constexpr int HelloTimeoutMs = 5000;
    static constexpr int HandshakeTimeoutMs = 5000;
    static constexpr int PingIntervalMs = 15000;

    struct Parts
    {
        ApiProtocol *protocol = nullptr;
        ApiState *state = nullptr;
        ApiTokenRegistry *tokens = nullptr;
        ApiPairing *pairing = nullptr; // opcional: sem ele, pair é recusado como antes do hello
        ApiClientIds *ids = nullptr;   // opcional: sem ele, um contador próprio
    };

    explicit WebSocketApiServer(Parts parts, QObject *parent = nullptr);
    ~WebSocketApiServer() override;

    ListenOutcome listen(int port) override;
    void close() override;
    bool isListening() const override { return m_tcp.isListening(); }
    int port() const override { return m_tcp.serverPort(); }

    QList<ApiClientInfo> clients() const;
    // false se o id não existe (já saiu).
    bool disconnectClient(int id);
    // Token principal trocado ou extra revogado: quem entrou com ele sai na hora.
    void disconnectToken(const QString &tokenId);
    void setHelloTimeout(int ms) { m_helloTimeoutMs = ms; }
    // Sem pong de um ping até o próximo, o cliente cai. Para testes.
    void setPingInterval(int ms);

signals:
    void clientConnected(const fourclip::ApiClientInfo &client);
    void clientDisconnected(int id);

private:
    struct Connection
    {
        QPointer<QWebSocket> socket;
        ApiClientInfo info;
        bool authenticated = false;
        bool closing = false;      // o servidor fechou: não executa nem recebe mais nada
        bool awaitingPong = false; // ping mandado e ainda sem resposta
        int pairFailures = 0;
    };

    void acceptTcp();
    void acceptWebSocket();
    void track(QWebSocket *socket);
    void makeRoomForPending();
    void receive(int id, const QString &message);
    void greet(Connection &connection, const QByteArray &message);
    void authenticate(Connection &connection, const ApiProtocol::Greeting &hello);
    QJsonObject identityFor(ApiPermissions permissions) const;
    void pair(Connection &connection, const ApiProtocol::Greeting &request);
    bool canRead(const Connection &connection) const;
    static QJsonObject pairingError(const QJsonValue &id, ApiPairing::Outcome outcome);
    void forget(int id);
    void send(QWebSocket *socket, const QJsonObject &message);
    void broadcast(const QJsonObject &message);
    void pingClients();
    qsizetype authenticatedCount() const;
    QList<int> pendingIds() const;
    void closeConnection(int id, int code, const QString &reason);

    Parts m_parts;
    QTcpServer m_tcp;
    QWebSocketServer m_server;
    QTimer m_pingTimer;
    QHash<int, Connection> m_connections;
    ApiClientIds m_ownIds;
    ApiClientIds *m_ids = nullptr;
    int m_helloTimeoutMs = HelloTimeoutMs;
};

} // namespace fourclip
