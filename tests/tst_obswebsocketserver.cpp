#include "ObsWsBatch.h"
#include "ObsWsNames.h"
#include "WebSocketApiServer.h"
#include "ObsWsTestRig.h"

#include <QSet>
#include <QTest>

#include <utility>

using namespace fourclip;
using fourclip::test::ApiTestRig;
using fourclip::test::ObsWsTestRig;

namespace {

namespace Sub = ObsWs::EventSubscription;

// Espera um evento deste tipo; vazio se não chegou.
QJsonObject waitEvent(QWebSocket *client, const QString &type, int timeoutMs = ObsWsTestRig::WaitMs)
{
    QSignalSpy received(client, &QWebSocket::textMessageReceived);
    for (qsizetype i = 0;; ++i) {
        if (received.size() <= i && !received.wait(timeoutMs))
            return {};
        const QJsonObject message = ApiTestRig::parse(received.at(i).first().toString());
        const QJsonObject d = message.value(QStringLiteral("d")).toObject();
        if (message.value(QStringLiteral("op")).toInt() == int(ObsWs::OpCode::Event)
            && d.value(QStringLiteral("eventType")).toString() == type)
            return d;
    }
}

} // namespace

// O servidor obs-websocket de verdade, por loopback: Hello, Identify, pedidos, lotes, eventos.
class TestObsWebSocketServer : public QObject
{
    Q_OBJECT

private:
    ObsWsTestRig *rig = nullptr;

    QString sceneUuid(InputId id) const { return ObsWsNames::uuid(QStringLiteral("input:%1").arg(id)); }

    int closeCodeAfterIdentify(const QJsonObject &data)
    {
        QWebSocket *client = rig->connectClient();
        return ApiTestRig::closeCodeAfter(client, ObsWsTestRig::message(ObsWs::OpCode::Identify, data));
    }

private slots:
    void init()
    {
        rig = new ObsWsTestRig;
        QVERIFY(rig->server->isListening());
    }

    void cleanup() { delete rig; }

    void helloCarriesTheChallenge()
    {
        QJsonObject hello;
        rig->connectClient(&hello);
        QCOMPARE(hello.value(QStringLiteral("op")).toInt(), int(ObsWs::OpCode::Hello));
        const QJsonObject d = hello.value(QStringLiteral("d")).toObject();
        QCOMPARE(d.value(QStringLiteral("rpcVersion")).toInt(), 1);
        QCOMPARE(d.value(QStringLiteral("obsWebSocketVersion")).toString(), QString(ObsWs::ObsWebSocketVersion));
        const QJsonObject auth = d.value(QStringLiteral("authentication")).toObject();
        QVERIFY(!auth.value(QStringLiteral("salt")).toString().isEmpty());
        QVERIFY(!auth.value(QStringLiteral("challenge")).toString().isEmpty());
        QJsonObject other;
        rig->connectClient(&other);
        const QJsonObject otherAuth = other.value(QStringLiteral("d")).toObject().value(QStringLiteral("authentication")).toObject();
        QCOMPARE(otherAuth.value(QStringLiteral("salt")), auth.value(QStringLiteral("salt")));
        QVERIFY(otherAuth.value(QStringLiteral("challenge")) != auth.value(QStringLiteral("challenge")));
    }

    void principalAndDeviceTokensIdentify()
    {
        QSignalSpy connected(rig->server, &ObsWebSocketServer::clientConnected);
        rig->identifiedClient();
        const QString device = rig->api.tokens->issue(QStringLiteral("Companion"), ApiPermission::Read);
        rig->identifiedClient(device);
        QCOMPARE(connected.size(), 2);
        const QList<ApiClientInfo> clients = rig->server->clients();
        QCOMPARE(clients.size(), 2);
        QCOMPARE(clients.at(0).protocol, ApiClientInfo::ObsWebSocketProtocol);
        QCOMPARE(clients.at(0).tokenId, ApiPrincipalTokenId);
        QCOMPARE(clients.at(1).tokenName, QStringLiteral("Companion"));
    }

    void identifyFailuresClose()
    {
        QJsonObject hello;
        QWebSocket *client = rig->connectClient(&hello);
        QCOMPARE(ApiTestRig::closeCodeAfter(client, ObsWsTestRig::identifyMessage(ObsWsTestRig::authentication(hello, QStringLiteral("stk_errado")))),
                 int(ObsWs::CloseCode::AuthenticationFailed));
        QCOMPARE(closeCodeAfterIdentify({{QStringLiteral("rpcVersion"), 1}}), int(ObsWs::CloseCode::AuthenticationFailed));
        QCOMPARE(closeCodeAfterIdentify({{QStringLiteral("rpcVersion"), 2}, {QStringLiteral("authentication"), QStringLiteral("x")}}),
                 int(ObsWs::CloseCode::UnsupportedRpcVersion));
        QVERIFY(rig->server->clients().isEmpty());
    }

    void requestBeforeIdentifyCloses()
    {
        QWebSocket *client = rig->connectClient();
        QCOMPARE(ApiTestRig::closeCodeAfter(client, ObsWsTestRig::requestMessage(QStringLiteral("GetVersion"))),
                 int(ObsWs::CloseCode::NotIdentified));
    }

    void silentClientClosesAfterTimeout()
    {
        rig->server->setIdentifyTimeout(50);
        QWebSocket *client = rig->connectClient();
        QCOMPARE(ApiTestRig::closeCodeAfter(client, QString()), int(ObsWs::CloseCode::NotIdentified));
    }

    void secondIdentifyCloses()
    {
        QWebSocket *client = rig->identifiedClient();
        QCOMPARE(ApiTestRig::closeCodeAfter(client, ObsWsTestRig::identifyMessage(QStringLiteral("x"))),
                 int(ObsWs::CloseCode::AlreadyIdentified));
        QTRY_VERIFY(rig->server->clients().isEmpty());
    }

    void binaryAndBrokenMessagesClose()
    {
        QWebSocket *client = rig->identifiedClient();
        QSignalSpy disconnected(client, &QWebSocket::disconnected);
        client->sendBinaryMessage(QByteArray("\x81\xa2op", 4));
        QVERIFY(disconnected.wait(ObsWsTestRig::WaitMs));
        QCOMPARE(int(client->closeCode()), int(ObsWs::CloseCode::MessageDecodeError));
        QWebSocket *other = rig->identifiedClient();
        QCOMPARE(ApiTestRig::closeCodeAfter(other, QStringLiteral(R"({"op":6,"d":{"requestId":"1"}})")),
                 int(ObsWs::CloseCode::MissingDataField));
    }

    void requestsAnswerWithTheirId()
    {
        QWebSocket *client = rig->identifiedClient();
        const QJsonObject reply = ObsWsTestRig::next(client, ObsWsTestRig::requestMessage(QStringLiteral("GetVersion"), {}, QStringLiteral("abc")));
        QCOMPARE(reply.value(QStringLiteral("op")).toInt(), int(ObsWs::OpCode::RequestResponse));
        const QJsonObject d = reply.value(QStringLiteral("d")).toObject();
        QCOMPARE(d.value(QStringLiteral("requestId")).toString(), QStringLiteral("abc"));
        QCOMPARE(d.value(QStringLiteral("requestType")).toString(), QStringLiteral("GetVersion"));
        QVERIFY(d.value(QStringLiteral("requestStatus")).toObject().value(QStringLiteral("result")).toBool());
        QCOMPARE(d.value(QStringLiteral("responseData")).toObject().value(QStringLiteral("obsVersion")).toString(),
                 QString(ObsWs::ObsCompatVersion));
        const QJsonObject unknown = ObsWsTestRig::request(client, QStringLiteral("SetSceneItemEnabled"));
        QCOMPARE(ObsWsTestRig::code(unknown), int(ObsWs::RequestStatus::UnknownRequestType));
        QVERIFY(!unknown.value(QStringLiteral("requestStatus")).toObject().value(QStringLiteral("result")).toBool());
    }

    void scenesAudioAndStatsOverTheWire()
    {
        QWebSocket *client = rig->identifiedClient();
        const QJsonObject list = ObsWsTestRig::request(client, QStringLiteral("GetSceneList"));
        QCOMPARE(list.value(QStringLiteral("responseData")).toObject().value(QStringLiteral("scenes")).toArray().size(),
                 rig->api.inputs->count());
        const QJsonObject cut = ObsWsTestRig::request(client, QStringLiteral("SetCurrentProgramScene"),
                                                      {{QStringLiteral("sceneUuid"), sceneUuid(3)}});
        QCOMPARE(ObsWsTestRig::code(cut), int(ObsWs::RequestStatus::Success));
        QCOMPARE(rig->api.switcher->programId(), 3);
        const QJsonObject mute = ObsWsTestRig::request(client, QStringLiteral("GetInputMute"),
                                                       {{QStringLiteral("inputName"), QStringLiteral("Master")}});
        QCOMPARE(mute.value(QStringLiteral("responseData")).toObject().value(QStringLiteral("inputMuted")), QJsonValue(false));
        const QJsonObject volume = ObsWsTestRig::request(client, QStringLiteral("SetInputVolume"),
                                                         {{QStringLiteral("inputName"), QStringLiteral("Master")},
                                                          {QStringLiteral("inputVolumeDb"), -3.0}});
        QCOMPARE(ObsWsTestRig::code(volume), int(ObsWs::RequestStatus::Success));
        QCOMPARE(rig->audio->data(rig->audio->index(0), AudioModel::VolumeDbRole).toDouble(), -3.0);
        const QJsonObject stats = ObsWsTestRig::request(client, QStringLiteral("GetStats"));
        QVERIFY(stats.value(QStringLiteral("responseData")).toObject().value(QStringLiteral("webSocketSessionIncomingMessages")).toInt() >= 5);
    }

    void batchOverTheWire()
    {
        QWebSocket *client = rig->identifiedClient();
        const QJsonArray list{
            QJsonObject{{QStringLiteral("requestType"), QStringLiteral("SetCurrentPreviewScene")},
                        {QStringLiteral("requestData"), QJsonObject{{QStringLiteral("sceneUuid"), sceneUuid(5)}}}},
            QJsonObject{{QStringLiteral("requestType"), QStringLiteral("Sleep")},
                        {QStringLiteral("requestData"), QJsonObject{{QStringLiteral("sleepMillis"), 30}}}},
            QJsonObject{{QStringLiteral("requestType"), QStringLiteral("Nope")}},
            QJsonObject{{QStringLiteral("requestType"), QStringLiteral("GetVersion")}},
        };
        const QJsonObject reply = ObsWsTestRig::next(
            client, ObsWsTestRig::message(ObsWs::OpCode::RequestBatch, {{QStringLiteral("requestId"), QStringLiteral("lote")},
                                                                        {QStringLiteral("haltOnFailure"), true},
                                                                        {QStringLiteral("requests"), list}}));
        QCOMPARE(reply.value(QStringLiteral("op")).toInt(), int(ObsWs::OpCode::RequestBatchResponse));
        const QJsonObject d = reply.value(QStringLiteral("d")).toObject();
        QCOMPARE(d.value(QStringLiteral("requestId")).toString(), QStringLiteral("lote"));
        QCOMPARE(d.value(QStringLiteral("results")).toArray().size(), 3); // parou no Nope
        QCOMPARE(rig->api.switcher->previewId(), 5);
        QCOMPARE(ApiTestRig::closeCodeAfter(client, ObsWsTestRig::message(ObsWs::OpCode::RequestBatch,
                                                                          {{QStringLiteral("requestId"), QStringLiteral("x")},
                                                                           {QStringLiteral("executionType"), -1},
                                                                           {QStringLiteral("requests"), QJsonArray()}})),
                 int(ObsWs::CloseCode::InvalidDataFieldValue));
    }

    void eventsFollowSubscriptions()
    {
        QWebSocket *scenes = rig->identifiedClient({}, Sub::Scenes);
        QWebSocket *outputs = rig->identifiedClient({}, Sub::Outputs);
        QSignalSpy outputsReceived(outputs, &QWebSocket::textMessageReceived);
        rig->api.switcher->cutDirect(3);
        const QJsonObject event = waitEvent(scenes, QStringLiteral("CurrentProgramSceneChanged"));
        QCOMPARE(event.value(QStringLiteral("eventIntent")).toInt(), Sub::Scenes);
        QCOMPARE(event.value(QStringLiteral("eventData")).toObject().value(QStringLiteral("sceneUuid")).toString(), sceneUuid(3));
        QTest::qWait(100);
        QVERIFY(outputsReceived.isEmpty());

        // Reidentify troca as inscrições.
        const QJsonObject identified = ObsWsTestRig::next(
            outputs, ObsWsTestRig::message(ObsWs::OpCode::Reidentify, {{QStringLiteral("eventSubscriptions"), Sub::Scenes | Sub::Inputs}}));
        QCOMPARE(identified.value(QStringLiteral("op")).toInt(), int(ObsWs::OpCode::Identified));
        rig->api.switcher->cutDirect(2);
        QVERIFY(!waitEvent(outputs, QStringLiteral("CurrentProgramSceneChanged")).isEmpty());
        rig->audio->toggleMute(1);
        const QJsonObject muted = waitEvent(outputs, QStringLiteral("InputMuteStateChanged"));
        QCOMPARE(muted.value(QStringLiteral("eventData")).toObject().value(QStringLiteral("inputName")).toString(), QStringLiteral("Mic Púlpito"));
        QVERIFY(muted.value(QStringLiteral("eventData")).toObject().value(QStringLiteral("inputMuted")).toBool());
    }

    // Renomear ou mover o input no ar muda a lista de cenas, não a cena no ar (como no OBS).
    void renamingOrMovingTheProgramInputIsNotASceneChange()
    {
        QWebSocket *client = rig->identifiedClient({}, Sub::Scenes);
        const InputId program = rig->api.switcher->programId();
        Input renamed = *rig->api.inputs->find(program);
        renamed.name = QStringLiteral("Outro nome");
        QSignalSpy received(client, &QWebSocket::textMessageReceived);
        QVERIFY(rig->api.inputs->replace(renamed));
        QVERIFY(!waitEvent(client, QStringLiteral("SceneListChanged")).isEmpty());
        QVERIFY(rig->api.inputs->move(program, 3));
        QVERIFY(!waitEvent(client, QStringLiteral("SceneListChanged")).isEmpty());
        QTest::qWait(100);
        for (const QList<QVariant> &message : std::as_const(received)) {
            const QJsonObject d = ApiTestRig::parse(message.first().toString()).value(QStringLiteral("d")).toObject();
            QVERIFY2(d.value(QStringLiteral("eventType")).toString() != QStringLiteral("CurrentProgramSceneChanged"),
                     "CurrentProgramSceneChanged sem troca de input");
        }
        rig->api.switcher->cutDirect(rig->api.switcher->previewId());
        QVERIFY(!waitEvent(client, QStringLiteral("CurrentProgramSceneChanged")).isEmpty());
    }

    void tooManyBatchesAtOnceClose()
    {
        QWebSocket *client = rig->identifiedClient();
        const auto sleeping = [](int ms) {
            const QJsonArray list{QJsonObject{{QStringLiteral("requestType"), QStringLiteral("Sleep")},
                                              {QStringLiteral("requestData"), QJsonObject{{QStringLiteral("sleepMillis"), ms}}}}};
            return ObsWsTestRig::message(ObsWs::OpCode::RequestBatch,
                                         {{QStringLiteral("requestId"), QStringLiteral("lote")}, {QStringLiteral("requests"), list}});
        };
        // Lotes que terminam liberam a vaga.
        for (int i = 0; i < ObsWebSocketServer::MaxBatchesPerClient + 2; ++i)
            QCOMPARE(ObsWsTestRig::next(client, sleeping(0)).value(QStringLiteral("op")).toInt(),
                     int(ObsWs::OpCode::RequestBatchResponse));
        for (int i = 0; i < ObsWebSocketServer::MaxBatchesPerClient; ++i)
            client->sendTextMessage(sleeping(ObsWsBatch::MaxSleepMs));
        QCOMPARE(ApiTestRig::closeCodeAfter(client, sleeping(ObsWsBatch::MaxSleepMs)), int(ObsWs::CloseCode::InvalidDataFieldValue));
    }

    void outputEventsCarryTheState()
    {
        QWebSocket *client = rig->identifiedClient({}, Sub::Outputs);
        rig->api.output->toggleRecording();
        const QJsonObject started = waitEvent(client, QStringLiteral("RecordStateChanged"));
        const QJsonObject data = started.value(QStringLiteral("eventData")).toObject();
        QVERIFY(data.value(QStringLiteral("outputActive")).toBool());
        QCOMPARE(data.value(QStringLiteral("outputState")).toString(), QStringLiteral("OBS_WEBSOCKET_OUTPUT_STARTED"));
    }

    void tokenWithoutPermissionCannotActNorRead()
    {
        const QString readOnly = rig->api.tokens->issue(QStringLiteral("Leitura"), ApiPermission::Read);
        QWebSocket *client = rig->identifiedClient(readOnly);
        const QJsonObject cut = ObsWsTestRig::request(client, QStringLiteral("SetCurrentProgramScene"),
                                                      {{QStringLiteral("sceneUuid"), sceneUuid(3)}});
        QCOMPARE(ObsWsTestRig::code(cut), int(ObsWs::RequestStatus::CannotAct));
        QCOMPARE(rig->api.switcher->programId(), 1);

        const QString blind = rig->api.tokens->issue(QStringLiteral("Cego"), ApiPermission::Inputs);
        QWebSocket *noRead = rig->identifiedClient(blind);
        QSignalSpy received(noRead, &QWebSocket::textMessageReceived);
        rig->api.switcher->cutDirect(4);
        QTest::qWait(100);
        QVERIFY(received.isEmpty());
    }

    void revokingAndClosingDisconnect()
    {
        const QString device = rig->api.tokens->issue(QStringLiteral("Companion"), ApiPermission::Read);
        QWebSocket *client = rig->identifiedClient(device);
        QSignalSpy disconnected(client, &QWebSocket::disconnected);
        QSignalSpy gone(rig->server, &ObsWebSocketServer::clientDisconnected);
        rig->server->disconnectToken(rig->api.tokens->tokens().first().id);
        QVERIFY(disconnected.wait(ObsWsTestRig::WaitMs));
        QCOMPARE(int(client->closeCode()), int(ObsWs::CloseCode::SessionInvalidated));
        QCOMPARE(gone.size(), 1);

        QWebSocket *other = rig->identifiedClient();
        QCOMPARE(rig->server->clients().size(), 1);
        QVERIFY(rig->server->disconnectClient(rig->server->clients().first().id));
        QVERIFY(rig->server->clients().isEmpty());
        QSignalSpy otherGone(other, &QWebSocket::disconnected);
        QVERIFY(otherGone.wait(ObsWsTestRig::WaitMs));

        QWebSocket *last = rig->identifiedClient();
        QSignalSpy lastGone(last, &QWebSocket::disconnected);
        rig->server->close();
        QVERIFY(lastGone.wait(ObsWsTestRig::WaitMs));
        QVERIFY(!rig->server->isListening());
    }

    // O WebSocket do 4clip e o obs-websocket com o mesmo contador: os ids da lista de clientes
    // nunca se repetem entre os dois.
    void sharedIdsAreUniqueAcrossServers()
    {
        ApiClientIds ids;
        WebSocketApiServer fourclip({rig->api.protocol.get(), rig->api.state, rig->api.tokens, nullptr, &ids});
        ObsWebSocketServer obs({rig->api.functions.get(), rig->api.state, rig->api.tokens, rig->targets(), nullptr, nullptr, &ids});
        QCOMPARE(fourclip.listen(0).ok(), true);
        QCOMPARE(obs.listen(0).ok(), true);
        delete std::exchange(rig->server, &obs);
        rig->identifiedClient();
        auto *native = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, &rig->api);
        QSignalSpy connected(native, &QWebSocket::connected);
        native->open(QUrl(QStringLiteral("ws://127.0.0.1:%1").arg(fourclip.port())));
        QVERIFY(connected.wait(ObsWsTestRig::WaitMs));
        const QJsonObject hello = ApiTestRig::exchange(native, ApiTestRig::hello(rig->api.token->value(), QStringLiteral("Deck")));
        QVERIFY(hello.value(QStringLiteral("ok")).toBool());
        rig->identifiedClient();
        QCOMPARE(obs.clients().size(), 2);
        QCOMPARE(fourclip.clients().size(), 1);
        QSet<int> seen;
        for (const ApiClientInfo &client : obs.clients() + fourclip.clients())
            seen.insert(client.id);
        QCOMPARE(seen.size(), 3);
        obs.close();
        fourclip.close();
        rig->server = nullptr;
    }
};

QTEST_MAIN(TestObsWebSocketServer)
#include "tst_obswebsocketserver.moc"
