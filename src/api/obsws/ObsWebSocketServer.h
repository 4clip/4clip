#pragma once

#include "ApiClientInfo.h"
#include "ApiClientToken.h"
#include "ApiServer.h"
#include "ApiTargets.h"
#include "ObsWsMessages.h"
#include "ObsWsRequests.h"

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

class ApiFunctions;
class ApiState;
class ApiTokenRegistry;
class AudioModel;
class ObsWsEvents;
class PerformanceStats;

// Servidor obs-websocket 5 (JSON, sem TLS: rede local): Companion, Touch Portal, Streamer.bot e
// outros que falam com o OBS controlam o 4clip. Cenas são os inputs; entradas de áudio, os canais
// do mixer (ObsWsRequests). Ao conectar, o servidor manda o Hello com o desafio; o cliente tem
// IdentifyTimeoutMs para mandar o Identify com a senha certa (o token principal ou um token de
// aparelho, ObsWsAuth). Depois, pedidos e lotes rodam com as permissões do token na hora, e os
// eventos (ObsWsEvents) chegam a quem se inscreveu neles e tem permissão de leitura.
//
// As mesmas defesas do WebSocketApiServer: limite de frame e mensagem antes e depois do
// Identify, MaxPendingClients esperando o Identify, MaxClients identificados, ping para quem
// sumiu, e conexão fechada pelo servidor não executa mais nada nem recebe eventos.
//
// Por que passa de 200 linhas: o ciclo de vida da sessão (Hello → Identify → pedidos e lotes →
// fechamento) e as defesas acima dependem todos da mesma tabela de sessões e do mesmo
// closeSession, que precisa valer na hora para todos. O que não depende dela já está fora:
// protocolo (ObsWsMessages), senha (ObsWsAuth), pedidos (ObsWsRequests), lotes (ObsWsBatch) e
// eventos (ObsWsEvents). Se crescer mais, o próximo corte é o Identify (identify/admit/reidentify).
class ObsWebSocketServer : public QObject, public ApiServer
{
    Q_OBJECT

public:
    static constexpr int MaxClients = 32;
    static constexpr int MaxPendingClients = 8;
    static constexpr int MaxMessageBytes = 256 * 1024; // lotes cabem
    static constexpr int MaxIdentifyBytes = 4 * 1024;
    static constexpr int MaxBatchesPerClient = 4; // em andamento; o seguinte fecha com 4005
    static constexpr int IdentifyTimeoutMs = 5000;
    static constexpr int HandshakeTimeoutMs = 5000;
    static constexpr int PingIntervalMs = 15000;

    struct Parts
    {
        ApiFunctions *functions = nullptr;
        ApiState *state = nullptr;
        ApiTokenRegistry *tokens = nullptr;
        ApiTargets targets;                // inputs, switcher e output
        AudioModel *audio = nullptr;       // opcional
        PerformanceStats *stats = nullptr; // opcional
        ApiClientIds *ids = nullptr;       // opcional: sem ele, um contador próprio
    };

    explicit ObsWebSocketServer(Parts parts, QObject *parent = nullptr);
    ~ObsWebSocketServer() override;

    ListenOutcome listen(int port) override;
    void close() override;
    bool isListening() const override { return m_tcp.isListening(); }
    int port() const override { return m_tcp.serverPort(); }

    QList<ApiClientInfo> clients() const;
    // false se o id não é de um cliente identificado daqui.
    bool disconnectClient(int id);
    // Token principal trocado ou extra revogado: quem entrou com ele sai na hora.
    void disconnectToken(const QString &tokenId);
    void setIdentifyTimeout(int ms) { m_identifyTimeoutMs = ms; }
    void setPingInterval(int ms) { m_pingTimer.setInterval(ms); }

signals:
    void clientConnected(const fourclip::ApiClientInfo &client);
    void clientDisconnected(int id);

private:
    struct Session
    {
        QPointer<QWebSocket> socket;
        ApiClientInfo info;
        QString challenge;
        bool identified = false;
        bool closing = false;
        bool awaitingPong = false;
        int subscriptions = ObsWs::EventSubscription::All;
        int batches = 0; // lotes em andamento
        qint64 incoming = 0;
        qint64 outgoing = 0;
    };

    void acceptTcp();
    void acceptWebSocket();
    void track(QWebSocket *socket);
    void makeRoomForPending();
    Session *liveSession(int id);
    void receive(int id, const QString &text);
    void dispatch(Session &session, const ObsWsMessage &message);
    void identify(Session &session, const QJsonObject &data);
    void admit(Session &session, const ApiGrant &grant, int subscriptions);
    void reidentify(Session &session, const QJsonObject &data);
    void request(Session &session, const QJsonObject &data);
    void batch(Session &session, const QJsonObject &data);
    void countBatch(Session &session, QObject *batch);
    std::optional<ObsWsCall> callFor(int id);
    void broadcast(int subscription, const QString &type, const QJsonObject &data);
    void send(Session &session, const QJsonObject &message);
    void pingClients();
    void forget(int id);
    qsizetype identifiedCount() const;
    QList<int> pendingIds() const;
    void closeSession(int id, ObsWs::CloseCode code, const QString &reason);

    Parts m_parts;
    ObsWsRequests m_requests;
    ObsWsEvents *m_events = nullptr;
    QTcpServer m_tcp;
    QWebSocketServer m_server;
    QTimer m_pingTimer;
    QHash<int, Session> m_sessions;
    ApiClientIds m_ownIds;
    ApiClientIds *m_ids = nullptr;
    QString m_salt;
    int m_identifyTimeoutMs = IdentifyTimeoutMs;
};

} // namespace fourclip
