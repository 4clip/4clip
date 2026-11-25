#include "ObsWebSocketServer.h"

#include "ApiSocketTools.h"
#include "ApiTokenRegistry.h"
#include "Logging.h"
#include "ObsWsAuth.h"
#include "ObsWsBatch.h"
#include "ObsWsEvents.h"

#include <QWebSocket>

#include <algorithm>
#include <utility>

namespace fourclip {

namespace {

const QString JsonSubprotocol = QStringLiteral("obswebsocket.json");

} // namespace

ObsWebSocketServer::ObsWebSocketServer(Parts parts, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
    , m_requests({parts.functions, parts.targets, parts.audio, parts.stats})
    , m_events(new ObsWsEvents(parts.state, parts.targets, parts.audio, this))
    , m_server(QStringLiteral("4clip"), QWebSocketServer::NonSecureMode)
    , m_ids(parts.ids ? parts.ids : &m_ownIds)
{
    Q_ASSERT(parts.functions && parts.state && parts.tokens);
    m_server.setHandshakeTimeout(HandshakeTimeoutMs);
    m_server.setSupportedSubprotocols({JsonSubprotocol}); // o obswebsocket.msgpack não é aceito
    m_pingTimer.setInterval(PingIntervalMs);
    connect(&m_pingTimer, &QTimer::timeout, this, &ObsWebSocketServer::pingClients);
    connect(&m_tcp, &QTcpServer::newConnection, this, &ObsWebSocketServer::acceptTcp);
    connect(&m_server, &QWebSocketServer::newConnection, this, &ObsWebSocketServer::acceptWebSocket);
    connect(m_events, &ObsWsEvents::occurred, this, &ObsWebSocketServer::broadcast);
}

ObsWebSocketServer::~ObsWebSocketServer()
{
    for (const Session &session : std::as_const(m_sessions)) {
        if (session.socket)
            session.socket->disconnect(this);
    }
}

// Um salt novo a cada vez que liga: um secret calculado antes não vale mais.
ListenOutcome ObsWebSocketServer::listen(int port)
{
    close();
    m_salt = ObsWsAuth::randomText();
    m_parts.tokens->prepareDerived(this, [salt = m_salt](const QString &password) { return ObsWsAuth::secret(password, salt); });
    const ListenOutcome outcome = listenOnAnyAddress(&m_tcp, port);
    if (outcome.ok()) {
        m_pingTimer.start();
        qCInfo(lcApi) << "obs-websocket na porta" << m_tcp.serverPort();
    }
    return outcome;
}

void ObsWebSocketServer::close()
{
    m_tcp.close();
    m_pingTimer.stop();
    m_parts.tokens->prepareDerived(this, {}); // desligado, nada derivado dos tokens fica na memória
    for (const int id : m_sessions.keys()) // fechar pode tirar da lista na hora
        closeSession(id, ObsWs::CloseCode(QWebSocketProtocol::CloseCodeGoingAway), tr("Servidor desligado."));
}

QList<ApiClientInfo> ObsWebSocketServer::clients() const
{
    QList<ApiClientInfo> result;
    for (const Session &session : m_sessions) {
        if (session.identified)
            result.append(session.info);
    }
    std::sort(result.begin(), result.end(), [](const auto &a, const auto &b) { return a.id < b.id; });
    return result;
}

bool ObsWebSocketServer::disconnectClient(int id)
{
    const auto session = m_sessions.constFind(id);
    if (session == m_sessions.cend() || !session->identified)
        return false;
    closeSession(id, ObsWs::CloseCode::SessionInvalidated, tr("Desconectado pelo operador."));
    return true;
}

void ObsWebSocketServer::disconnectToken(const QString &tokenId)
{
    for (const int id : m_sessions.keys()) {
        const auto session = m_sessions.constFind(id);
        if (session != m_sessions.cend() && session->identified && session->info.tokenId == tokenId)
            closeSession(id, ObsWs::CloseCode::SessionInvalidated, tr("Token trocado ou revogado."));
    }
}

void ObsWebSocketServer::acceptTcp()
{
    while (m_tcp.hasPendingConnections())
        m_server.handleConnection(m_tcp.nextPendingConnection());
}

void ObsWebSocketServer::acceptWebSocket()
{
    while (m_server.hasPendingConnections()) {
        QWebSocket *socket = m_server.nextPendingConnection();
        socket->setParent(this);
        ApiSocketTools::limitIncoming(socket, MaxIdentifyBytes);
        if (identifiedCount() >= MaxClients) {
            connect(socket, &QWebSocket::disconnected, socket, &QObject::deleteLater);
            ApiSocketTools::closeSocket(socket, int(ObsWs::CloseCode::UnknownReason), tr("Limite de clientes atingido."));
            continue;
        }
        makeRoomForPending();
        track(socket);
    }
}

void ObsWebSocketServer::track(QWebSocket *socket)
{
    const int id = m_ids->next();
    ApiClientInfo info{id, {}, ApiSocketTools::peerAddress(socket), {}, {}, {}, ApiClientInfo::ObsWebSocketProtocol};
    Session &session = m_sessions.insert(id, {socket, info, ObsWsAuth::randomText()}).value();
    connect(socket, &QWebSocket::textMessageReceived, this, [this, id](const QString &text) { receive(id, text); });
    connect(socket, &QWebSocket::binaryMessageReceived, this, [this, id] {
        closeSession(id, ObsWs::CloseCode::MessageDecodeError, tr("O 4clip só aceita JSON em mensagens de texto."));
    });
    connect(socket, &QWebSocket::pong, this, [this, id] {
        const auto found = m_sessions.find(id);
        if (found != m_sessions.end())
            found->awaitingPong = false;
    });
    connect(socket, &QWebSocket::disconnected, this, [this, id] { forget(id); });
    QTimer::singleShot(m_identifyTimeoutMs, socket, [this, id] {
        if (pendingIds().contains(id))
            closeSession(id, ObsWs::CloseCode::NotIdentified, tr("Nenhum Identify recebido a tempo."));
    });
    send(session, ObsWsMessages::hello(session.challenge, m_salt));
}

// Quem ainda não se identificou não pode ocupar as vagas: o mais antigo dá lugar ao novo.
void ObsWebSocketServer::makeRoomForPending()
{
    const QList<int> pending = pendingIds();
    for (qsizetype i = 0; i + MaxPendingClients <= pending.size(); ++i)
        closeSession(pending.at(i), ObsWs::CloseCode::NotIdentified, tr("Muitas conexões esperando o Identify."));
}

ObsWebSocketServer::Session *ObsWebSocketServer::liveSession(int id)
{
    const auto found = m_sessions.find(id);
    if (found == m_sessions.end() || found->closing || !found->socket
        || found->socket->state() != QAbstractSocket::ConnectedState)
        return nullptr;
    return &found.value();
}

void ObsWebSocketServer::receive(int id, const QString &text)
{
    Session *session = liveSession(id);
    if (!session)
        return;
    session->awaitingPong = false;
    ++session->incoming;
    const ObsWsParsed parsed = ObsWsMessages::parse(text);
    if (!parsed.message) {
        closeSession(id, parsed.closeCode, parsed.reason);
        return;
    }
    dispatch(*session, *parsed.message);
}

void ObsWebSocketServer::dispatch(Session &session, const ObsWsMessage &message)
{
    const int id = session.info.id;
    if (!session.identified && message.op != ObsWs::OpCode::Identify) {
        closeSession(id, ObsWs::CloseCode::NotIdentified, tr("Mande primeiro o Identify."));
        return;
    }
    switch (message.op) {
    case ObsWs::OpCode::Identify:
        if (session.identified)
            closeSession(id, ObsWs::CloseCode::AlreadyIdentified, tr("A conexão já está identificada."));
        else
            identify(session, message.data);
        return;
    case ObsWs::OpCode::Reidentify: reidentify(session, message.data); return;
    case ObsWs::OpCode::Request: request(session, message.data); return;
    case ObsWs::OpCode::RequestBatch: batch(session, message.data); return;
    default: closeSession(id, ObsWs::CloseCode::UnknownOpCode, tr("OpCode desconhecido.")); return;
    }
}

void ObsWebSocketServer::identify(Session &session, const QJsonObject &data)
{
    const int id = session.info.id;
    const ObsWsIdentify asked = ObsWsMessages::identify(data);
    if (asked.error) {
        closeSession(id, *asked.error, asked.reason);
        return;
    }
    const auto finish = [challenge = session.challenge](const QByteArray &secret) {
        return ObsWsAuth::response(secret, challenge);
    };
    const std::optional<ApiGrant> grant = m_parts.tokens->authenticateDerived(this, finish, asked.authentication);
    if (!grant) {
        qCInfo(lcApi) << "Senha do obs-websocket recusada de" << session.info.address;
        closeSession(id, ObsWs::CloseCode::AuthenticationFailed, tr("Senha inválida."));
        return;
    }
    if (identifiedCount() >= MaxClients) {
        closeSession(id, ObsWs::CloseCode::UnknownReason, tr("Limite de clientes atingido."));
        return;
    }
    admit(session, *grant, asked.subscriptions.value_or(ObsWs::EventSubscription::All));
}

void ObsWebSocketServer::admit(Session &session, const ApiGrant &grant, int subscriptions)
{
    session.identified = true;
    session.subscriptions = subscriptions;
    session.info.connectedAt = QDateTime::currentDateTime();
    session.info.tokenId = grant.tokenId;
    session.info.tokenName = grant.tokenName;
    ApiSocketTools::limitIncoming(session.socket, MaxMessageBytes);
    m_parts.tokens->markUsed(grant.tokenId);
    send(session, ObsWsMessages::identified());
    qCInfo(lcApi) << "Cliente obs-websocket conectado:" << session.info.address << grant.tokenId;
    emit clientConnected(session.info);
}

void ObsWebSocketServer::reidentify(Session &session, const QJsonObject &data)
{
    const ObsWsIdentify asked = ObsWsMessages::reidentify(data);
    if (asked.error) {
        closeSession(session.info.id, *asked.error, asked.reason);
        return;
    }
    session.subscriptions = asked.subscriptions.value_or(session.subscriptions);
    send(session, ObsWsMessages::identified());
}

// O pedido pode mexer no switcher e disparar eventos: a sessão é procurada de novo para responder.
void ObsWebSocketServer::request(Session &session, const QJsonObject &data)
{
    const int id = session.info.id;
    if (const std::optional<ObsWsParsed> invalid = ObsWsMessages::checkRequest(data)) {
        closeSession(id, invalid->closeCode, invalid->reason);
        return;
    }
    const std::optional<ObsWsCall> call = callFor(id);
    const QString type = data.value(QStringLiteral("requestType")).toString();
    const ObsWsResult result = m_requests.run(type, data.value(QStringLiteral("requestData")), *call);
    if (Session *live = liveSession(id))
        send(*live, ObsWsMessages::requestResponse(type, data.value(QStringLiteral("requestId")), result));
}

// O lote vive com o socket: se a conexão some no meio de um Sleep, ele some junto. Cada lote
// pode prender um timer e o seu JSON por até MaxRequests × MaxSleepMs: por isso o teto por conexão.
void ObsWebSocketServer::batch(Session &session, const QJsonObject &data)
{
    const int id = session.info.id;
    if (const std::optional<ObsWsBatch::Invalid> invalid = ObsWsBatch::validate(data)) {
        closeSession(id, invalid->code, invalid->reason);
        return;
    }
    if (session.batches >= MaxBatchesPerClient) {
        closeSession(id, ObsWs::CloseCode::InvalidDataFieldValue,
                     tr("Lotes demais em andamento (máximo %1).").arg(MaxBatchesPerClient));
        return;
    }
    auto *running = new ObsWsBatch({&m_requests, [this, id] { return callFor(id); }}, data, session.socket);
    countBatch(session, running);
    connect(running, &ObsWsBatch::finished, this, [this, id](const QJsonObject &response) {
        if (Session *live = liveSession(id))
            send(*live, response);
    });
    running->start();
}

// Conta o lote na sessão até ele sumir (terminou, parou ou o socket se foi).
void ObsWebSocketServer::countBatch(Session &session, QObject *batch)
{
    ++session.batches;
    connect(batch, &QObject::destroyed, this, [this, id = session.info.id] {
        const auto found = m_sessions.find(id);
        if (found != m_sessions.end())
            --found->batches;
    });
}

std::optional<ObsWsCall> ObsWebSocketServer::callFor(int id)
{
    const Session *session = liveSession(id);
    if (!session || !session->identified)
        return std::nullopt;
    return ObsWsCall{m_parts.tokens->permissions(session->info.tokenId), session->incoming, session->outgoing};
}

void ObsWebSocketServer::broadcast(int subscription, const QString &type, const QJsonObject &data)
{
    const QJsonObject message = ObsWsMessages::event(subscription, type, data);
    for (const int id : m_sessions.keys()) {
        Session *session = liveSession(id);
        if (!session || !session->identified || !(session->subscriptions & subscription))
            continue;
        if (m_parts.tokens->permissions(session->info.tokenId).testFlag(ApiPermission::Read))
            send(*session, message);
    }
}

void ObsWebSocketServer::send(Session &session, const QJsonObject &message)
{
    ++session.outgoing;
    ApiSocketTools::sendJson(session.socket, message);
}

// Quem não respondeu ao ping anterior sumiu sem fechar: cai e libera a vaga.
void ObsWebSocketServer::pingClients()
{
    for (const int id : m_sessions.keys()) {
        Session *session = liveSession(id);
        if (!session || !session->identified)
            continue;
        if (session->awaitingPong) {
            qCInfo(lcApi) << "Cliente obs-websocket sem resposta ao ping:" << session->info.address;
            session->socket->abort(); // disconnected → forget → clientDisconnected
            continue;
        }
        session->awaitingPong = true;
        session->socket->ping();
    }
}

void ObsWebSocketServer::forget(int id)
{
    const Session session = m_sessions.take(id);
    if (session.socket)
        session.socket->deleteLater();
    if (session.identified)
        emit clientDisconnected(id);
}

qsizetype ObsWebSocketServer::identifiedCount() const
{
    return std::count_if(m_sessions.cbegin(), m_sessions.cend(), [](const Session &session) { return session.identified; });
}

// Do mais antigo para o mais novo (ids crescem).
QList<int> ObsWebSocketServer::pendingIds() const
{
    QList<int> ids;
    for (auto it = m_sessions.cbegin(); it != m_sessions.cend(); ++it) {
        if (!it->identified && !it->closing)
            ids.append(it.key());
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

// Fechada pelo servidor, a sessão para na hora: sai da lista de clientes, não executa mais
// pedidos nem recebe eventos, mesmo que o outro lado demore (ou se recuse) a responder ao close.
void ObsWebSocketServer::closeSession(int id, ObsWs::CloseCode code, const QString &reason)
{
    const auto session = m_sessions.find(id);
    if (session == m_sessions.end() || session->closing)
        return;
    session->closing = true;
    const bool wasClient = std::exchange(session->identified, false);
    const QPointer<QWebSocket> socket = session->socket; // fechar pode tirar da lista na hora
    ApiSocketTools::closeSocket(socket, int(code), reason);
    if (wasClient)
        emit clientDisconnected(id);
}

} // namespace fourclip
