#include "WebSocketApiServer.h"

#include "ApiProtocol.h"
#include "ApiState.h"
#include "ApiToken.h"
#include "Logging.h"

#include <QJsonDocument>
#include <QTimer>
#include <QWebSocket>

#include <algorithm>
#include <utility>

namespace take {

namespace {

// Um cliente que não responde ao fechamento é derrubado depois disto.
constexpr int CloseGraceMs = 1000;

QString peerAddress(const QWebSocket *socket)
{
    bool isIpv4 = false;
    const quint32 ipv4 = socket->peerAddress().toIPv4Address(&isIpv4);
    return isIpv4 ? QHostAddress(ipv4).toString() : socket->peerAddress().toString();
}

// O frame também: sem isso o Qt junta um frame inteiro (de qualquer tamanho) antes de olhar o
// tamanho da mensagem. Acima do limite, o Qt fecha com 1009.
void limitIncoming(QWebSocket *socket, int bytes)
{
    socket->setMaxAllowedIncomingFrameSize(quint64(bytes));
    socket->setMaxAllowedIncomingMessageSize(quint64(bytes));
}

} // namespace

WebSocketApiServer::WebSocketApiServer(Parts parts, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
    , m_server(QStringLiteral("Take"), QWebSocketServer::NonSecureMode)
{
    Q_ASSERT(parts.protocol && parts.state && parts.token);
    m_server.setHandshakeTimeout(HandshakeTimeoutMs);
    m_pingTimer.setInterval(PingIntervalMs);
    connect(&m_pingTimer, &QTimer::timeout, this, &WebSocketApiServer::pingClients);
    connect(&m_tcp, &QTcpServer::newConnection, this, &WebSocketApiServer::acceptTcp);
    connect(&m_server, &QWebSocketServer::newConnection, this, &WebSocketApiServer::acceptWebSocket);
    connect(parts.state, &ApiState::eventOccurred, this, [this](const QString &name, const QJsonObject &data) {
        broadcast(ApiProtocol::event(name, data));
    });
}

WebSocketApiServer::~WebSocketApiServer()
{
    for (const Connection &connection : std::as_const(m_connections)) {
        if (connection.socket)
            connection.socket->disconnect(this);
    }
}

ListenOutcome WebSocketApiServer::listen(int port)
{
    close();
    const ListenOutcome outcome = listenOnAnyAddress(&m_tcp, port);
    if (outcome.ok()) {
        m_pingTimer.start();
        qCInfo(lcApi) << "WebSocket da API na porta" << m_tcp.serverPort();
    }
    return outcome;
}

void WebSocketApiServer::close()
{
    m_tcp.close();
    m_pingTimer.stop();
    for (const int id : m_connections.keys()) // fechar pode tirar da lista na hora
        closeConnection(id, QWebSocketProtocol::CloseCodeGoingAway, tr("Servidor desligado."));
}

QList<ApiClientInfo> WebSocketApiServer::clients() const
{
    QList<ApiClientInfo> result;
    for (const Connection &connection : m_connections) {
        if (connection.authenticated)
            result.append(connection.info);
    }
    std::sort(result.begin(), result.end(), [](const auto &a, const auto &b) { return a.id < b.id; });
    return result;
}

bool WebSocketApiServer::disconnectClient(int id)
{
    const auto connection = m_connections.constFind(id);
    if (connection == m_connections.cend() || !connection->authenticated)
        return false;
    closeConnection(id, ApiProtocol::CloseDisconnected, tr("Desconectado pelo operador."));
    return true;
}

void WebSocketApiServer::disconnectAll()
{
    for (const int id : m_connections.keys())
        closeConnection(id, ApiProtocol::CloseUnauthorized, tr("Token trocado."));
}

void WebSocketApiServer::setPingInterval(int ms)
{
    m_pingTimer.setInterval(ms);
}

// A porta é nossa; o QWebSocketServer só faz o handshake.
void WebSocketApiServer::acceptTcp()
{
    while (m_tcp.hasPendingConnections())
        m_server.handleConnection(m_tcp.nextPendingConnection());
}

void WebSocketApiServer::acceptWebSocket()
{
    while (m_server.hasPendingConnections()) {
        QWebSocket *socket = m_server.nextPendingConnection();
        socket->setParent(this);
        limitIncoming(socket, MaxHelloBytes);
        if (authenticatedCount() >= MaxClients) {
            connect(socket, &QWebSocket::disconnected, socket, &QObject::deleteLater);
            closeSocket(socket, ApiProtocol::CloseServerFull, tr("Limite de clientes atingido."));
            continue;
        }
        makeRoomForPending();
        track(socket);
    }
}

void WebSocketApiServer::track(QWebSocket *socket)
{
    const int id = m_nextId++;
    m_connections.insert(id, {socket, {id, {}, peerAddress(socket), {}}});
    connect(socket, &QWebSocket::textMessageReceived, this, [this, id](const QString &text) { receive(id, text); });
    connect(socket, &QWebSocket::binaryMessageReceived, this, [this, socket] {
        send(socket, ApiProtocol::error({}, QStringLiteral("binary_not_supported"),
                                        tr("Mande mensagens de texto (JSON).")));
    });
    connect(socket, &QWebSocket::pong, this, [this, id] {
        const auto connection = m_connections.find(id);
        if (connection != m_connections.end())
            connection->awaitingPong = false;
    });
    connect(socket, &QWebSocket::disconnected, this, [this, id] { forget(id); });
    QTimer::singleShot(m_helloTimeoutMs, socket, [this, id] {
        if (pendingIds().contains(id))
            closeConnection(id, ApiProtocol::CloseUnauthorized, tr("Nenhum hello recebido a tempo."));
    });
}

// Quem ainda não mandou o hello não pode ocupar as vagas: o mais antigo dá lugar ao novo.
void WebSocketApiServer::makeRoomForPending()
{
    const QList<int> pending = pendingIds();
    for (qsizetype i = 0; i + MaxPendingClients <= pending.size(); ++i)
        closeConnection(pending.at(i), ApiProtocol::CloseUnauthorized, tr("Muitas conexões esperando o hello."));
}

void WebSocketApiServer::receive(int id, const QString &message)
{
    const auto connection = m_connections.find(id);
    if (connection == m_connections.end() || connection->closing || !connection->socket
        || connection->socket->state() != QAbstractSocket::ConnectedState)
        return;
    connection->awaitingPong = false;
    if (!connection->authenticated)
        authenticate(*connection, message.toUtf8());
    else
        send(connection->socket, m_parts.protocol->reply(message.toUtf8()));
}

void WebSocketApiServer::authenticate(Connection &connection, const QByteArray &message)
{
    const int id = connection.info.id;
    const ApiProtocol::Hello hello = ApiProtocol::parseHello(message);
    if (!hello.valid) {
        closeConnection(id, ApiProtocol::CloseUnauthorized, tr("Mande primeiro um hello com o token."));
        return;
    }
    if (!m_parts.token->matches(hello.token)) {
        qCInfo(lcApi) << "Token recusado de" << connection.info.address;
        closeConnection(id, ApiProtocol::CloseUnauthorized, tr("Token inválido."));
        return;
    }
    if (authenticatedCount() >= MaxClients) {
        closeConnection(id, ApiProtocol::CloseServerFull, tr("Limite de clientes atingido."));
        return;
    }
    connection.authenticated = true;
    connection.info.name = hello.client; // vazio: a tela mostra "Sem nome" no idioma atual
    connection.info.connectedAt = QDateTime::currentDateTime();
    limitIncoming(connection.socket, MaxMessageBytes);
    send(connection.socket, ApiProtocol::helloReply(hello.id));
    qCInfo(lcApi) << "Cliente conectado:" << hello.client << connection.info.address;
    emit clientConnected(connection.info);
}

void WebSocketApiServer::forget(int id)
{
    const Connection connection = m_connections.take(id);
    if (connection.socket)
        connection.socket->deleteLater();
    if (connection.authenticated)
        emit clientDisconnected(id);
}

void WebSocketApiServer::send(QWebSocket *socket, const QJsonObject &message)
{
    if (socket)
        socket->sendTextMessage(QString::fromUtf8(QJsonDocument(message).toJson(QJsonDocument::Compact)));
}

void WebSocketApiServer::broadcast(const QJsonObject &message)
{
    for (const Connection &connection : std::as_const(m_connections)) {
        if (connection.authenticated)
            send(connection.socket, message);
    }
}

// Quem não respondeu ao ping anterior sumiu sem fechar: cai e libera a vaga.
void WebSocketApiServer::pingClients()
{
    for (const int id : m_connections.keys()) {
        const auto connection = m_connections.find(id);
        if (connection == m_connections.end() || !connection->authenticated || !connection->socket)
            continue;
        if (connection->awaitingPong) {
            qCInfo(lcApi) << "Cliente sem resposta ao ping:" << connection->info.address;
            connection->socket->abort(); // disconnected → forget → clientDisconnected
            continue;
        }
        connection->awaitingPong = true;
        connection->socket->ping();
    }
}

qsizetype WebSocketApiServer::authenticatedCount() const
{
    return std::count_if(m_connections.cbegin(), m_connections.cend(),
                         [](const Connection &connection) { return connection.authenticated; });
}

// Do mais antigo para o mais novo (ids crescem).
QList<int> WebSocketApiServer::pendingIds() const
{
    QList<int> ids;
    for (auto it = m_connections.cbegin(); it != m_connections.cend(); ++it) {
        if (!it->authenticated && !it->closing)
            ids.append(it.key());
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

// Fechada pelo servidor, a conexão para na hora: sai da lista de clientes, não executa mais
// funções nem recebe eventos, mesmo que o outro lado demore (ou se recuse) a responder ao close.
void WebSocketApiServer::closeConnection(int id, int code, const QString &reason)
{
    const auto connection = m_connections.find(id);
    if (connection == m_connections.end() || connection->closing)
        return;
    connection->closing = true;
    const bool wasClient = std::exchange(connection->authenticated, false);
    const QPointer<QWebSocket> socket = connection->socket; // fechar pode tirar da lista na hora
    closeSocket(socket, code, reason);
    if (wasClient)
        emit clientDisconnected(id);
}

void WebSocketApiServer::closeSocket(QWebSocket *socket, int code, const QString &reason)
{
    if (!socket)
        return;
    socket->close(QWebSocketProtocol::CloseCode(code), reason);
    QTimer::singleShot(CloseGraceMs, socket, [socket] { socket->abort(); });
}

} // namespace take
