#include "ApiFunctions.h"
#include "ApiProtocol.h"
#include "ApiState.h"
#include "ApiToken.h"
#include "DemoProject.h"
#include "FakeEngine.h"
#include "HttpApiServer.h"
#include "InputModel.h"
#include "MediaController.h"
#include "MemorySecretStore.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "RawWebSocket.h"
#include "RecordingController.h"
#include "StreamingController.h"
#include "SwitcherController.h"
#include "WebSocketApiServer.h"

#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSignalSpy>
#include <QTest>
#include <QWebSocket>


using namespace take;
using take::test::FakeEngine;
using take::test::RawWebSocket;
using take::test::closeCodeOf;

namespace {

constexpr int WaitMs = 5000;

QJsonObject parse(const QString &text)
{
    return QJsonDocument::fromJson(text.toUtf8()).object();
}

QString compact(const QJsonObject &json)
{
    return QString::fromUtf8(QJsonDocument(json).toJson(QJsonDocument::Compact));
}

} // namespace

// Os servidores de verdade, por loopback: WebSocket (hello, token, funções, eventos, erros) e
// HTTP (token por cabeçalho ou URL, state, funções). Porta 0: o sistema escolhe uma livre.
class TestApiServers : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    MediaController *media = nullptr;
    ApiToken *token = nullptr;
    ApiFunctions *functions = nullptr;
    ApiState *state = nullptr;
    ApiProtocol *protocol = nullptr;
    WebSocketApiServer *webSocket = nullptr;
    HttpApiServer *http = nullptr;
    QNetworkAccessManager *network = nullptr;

    QUrl webSocketUrl() const { return QUrl(QStringLiteral("ws://127.0.0.1:%1").arg(webSocket->port())); }

    QUrl httpUrl(const QString &pathAndQuery) const
    {
        return QUrl(QStringLiteral("http://127.0.0.1:%1%2").arg(http->port()).arg(pathAndQuery));
    }

    // Conecta e espera abrir. O cliente é filho do teste.
    QWebSocket *connectClient()
    {
        auto *client = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
        QSignalSpy connected(client, &QWebSocket::connected);
        client->open(webSocketUrl());
        if (!connected.wait(WaitMs))
            qWarning() << "WebSocket não conectou" << client->errorString();
        return client;
    }

    // Manda e espera a resposta (eventos causados pelo pedido podem chegar antes dela).
    static QJsonObject exchange(QWebSocket *client, const QString &message)
    {
        QSignalSpy received(client, &QWebSocket::textMessageReceived);
        client->sendTextMessage(message);
        for (qsizetype next = 0;; ++next) {
            if (received.size() <= next && !received.wait(WaitMs))
                return {};
            const QJsonObject reply = parse(received.at(next).first().toString());
            if (reply.value(QStringLiteral("type")).toString() != QStringLiteral("event"))
                return reply;
        }
    }

    QWebSocket *authenticatedClient(const QString &name = QStringLiteral("Teste"))
    {
        QWebSocket *client = connectClient();
        const QJsonObject reply = exchange(client, compact({{QStringLiteral("type"), QStringLiteral("hello")},
                                                            {QStringLiteral("token"), token->value()},
                                                            {QStringLiteral("client"), name}}));
        if (!reply.value(QStringLiteral("ok")).toBool())
            qWarning() << "hello recusado" << reply;
        return client;
    }

    static int closeCodeAfter(QWebSocket *client, const QString &message)
    {
        QSignalSpy disconnected(client, &QWebSocket::disconnected);
        if (!message.isNull())
            client->sendTextMessage(message);
        if (!disconnected.wait(WaitMs))
            return -1;
        return int(client->closeCode());
    }

    QNetworkReply *get(const QString &pathAndQuery, const QByteArray &bearer = {})
    {
        QNetworkRequest request(httpUrl(pathAndQuery));
        if (!bearer.isEmpty())
            request.setRawHeader("Authorization", "Bearer " + bearer);
        QNetworkReply *reply = network->get(request);
        QSignalSpy finished(reply, &QNetworkReply::finished);
        finished.wait(WaitMs);
        return reply;
    }

    static int status(QNetworkReply *reply)
    {
        return reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        const Project demo = makeDemoProject();
        inputs->setInputs(demo.inputs);
        switcher = new SwitcherController(engine, inputs, this);
        switcher->reset(demo.program, demo.preview);
        overlays = new OverlayController(engine, inputs, this);
        streaming = new StreamingController(&secrets, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, this);
        output = new OutputController(engine, streaming, recording, this);
        media = new MediaController(engine, inputs, this);
        const ApiTargets targets{inputs, switcher, overlays, output, media};
        token = new ApiToken(&secrets);
        token->ensure();
        functions = new ApiFunctions(targets);
        state = new ApiState(targets, this);
        protocol = new ApiProtocol(functions, state);
        webSocket = new WebSocketApiServer({protocol, state, token}, this);
        QVERIFY(webSocket->listen(0).ok());
        http = new HttpApiServer({functions, state, token}, this);
        QVERIFY(http->listen(0).ok());
        network = new QNetworkAccessManager(this);
    }

    void cleanup()
    {
        delete network;
        delete http;
        delete webSocket;
        delete protocol;
        delete state;
        delete functions;
        delete token;
        delete media;
        delete output;
        delete recording;
        delete streaming;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
    }

    void tokenIsRandomAndComparedExactly()
    {
        const QString first = token->value();
        QVERIFY(first.startsWith(QStringLiteral("stk_")));
        QVERIFY(first.size() > 40);
        QVERIFY(token->matches(first));
        QVERIFY(!token->matches(first.chopped(1)));
        QVERIFY(!token->matches(QString()));
        QVERIFY(token->masked().startsWith(first.left(8)));
        QVERIFY(!token->masked().contains(first.mid(8)));
        QVERIFY(token->regenerate() != first);
        QCOMPARE(ApiToken(&secrets).value(), token->value()); // guardado no cofre
    }

    void helloWithoutTokenCloses()
    {
        QWebSocket *client = connectClient();
        QCOMPARE(closeCodeAfter(client, QStringLiteral(R"({"type":"hello","client":"x"})")),
                 ApiProtocol::CloseUnauthorized);
        QVERIFY(webSocket->clients().isEmpty());
    }

    void wrongTokenCloses()
    {
        QWebSocket *client = connectClient();
        QCOMPARE(closeCodeAfter(client, QStringLiteral(R"({"type":"hello","token":"stk_errado"})")),
                 ApiProtocol::CloseUnauthorized);
    }

    void anythingBeforeHelloCloses()
    {
        QWebSocket *client = connectClient();
        QCOMPARE(closeCodeAfter(client, QStringLiteral(R"({"type":"state","id":"1"})")),
                 ApiProtocol::CloseUnauthorized);
    }

    void silentClientClosesAfterTimeout()
    {
        webSocket->setHelloTimeout(50);
        QWebSocket *client = connectClient();
        QCOMPARE(closeCodeAfter(client, QString()), ApiProtocol::CloseUnauthorized);
    }

    void functionRunsAndAnswersWithTheSameId()
    {
        QSignalSpy connected(webSocket, &WebSocketApiServer::clientConnected);
        QWebSocket *client = authenticatedClient(QStringLiteral("Stream Deck"));
        QCOMPARE(connected.size(), 1);
        QCOMPARE(webSocket->clients().size(), 1);
        QCOMPARE(webSocket->clients().first().name, QStringLiteral("Stream Deck"));
        QCOMPARE(webSocket->clients().first().address, QStringLiteral("127.0.0.1"));

        const QJsonObject reply
            = exchange(client, QStringLiteral(R"({"type":"function","id":"7","name":"CutDirect","params":{"input":3}})"));
        QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("result"));
        QCOMPARE(reply.value(QStringLiteral("id")).toString(), QStringLiteral("7"));
        QVERIFY(reply.value(QStringLiteral("ok")).toBool());
        QCOMPARE(switcher->programId(), 3);
    }

    void failedFunctionAnswersWithError()
    {
        QWebSocket *client = authenticatedClient();
        const QJsonObject reply
            = exchange(client, QStringLiteral(R"({"type":"function","id":1,"name":"PreviewInput","params":{"input":"99"}})"));
        QCOMPARE(reply.value(QStringLiteral("ok")).toBool(), false);
        QVERIFY(!reply.value(QStringLiteral("error")).toString().isEmpty());
    }

    void stateIsSentOnRequest()
    {
        QWebSocket *client = authenticatedClient();
        const QJsonObject reply = exchange(client, QStringLiteral(R"({"type":"state","id":"8"})"));
        QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("state"));
        QCOMPARE(reply.value(QStringLiteral("state")).toObject().value(QStringLiteral("program")).toObject().value(QStringLiteral("id")).toInt(), 1);
    }

    void eventsReachAuthenticatedClients()
    {
        QWebSocket *client = authenticatedClient();
        QWebSocket *stranger = connectClient(); // sem hello: não recebe eventos
        QSignalSpy strangerReceived(stranger, &QWebSocket::textMessageReceived);
        QSignalSpy received(client, &QWebSocket::textMessageReceived);
        switcher->selectPreview(2);
        QVERIFY(received.wait(WaitMs));
        const QJsonObject event = parse(received.first().first().toString());
        QCOMPARE(event.value(QStringLiteral("type")).toString(), QStringLiteral("event"));
        QCOMPARE(event.value(QStringLiteral("event")).toString(), QStringLiteral("preview"));
        QCOMPARE(event.value(QStringLiteral("data")).toObject().value(QStringLiteral("input")).toObject().value(QStringLiteral("id")).toInt(), 2);
        QTest::qWait(50);
        QVERIFY(strangerReceived.isEmpty());
    }

    void invalidJsonAnswersErrorAndKeepsConnection()
    {
        QWebSocket *client = authenticatedClient();
        const QJsonObject reply = exchange(client, QStringLiteral("isto não é json"));
        QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("error"));
        QCOMPARE(reply.value(QStringLiteral("code")).toString(), QStringLiteral("invalid_json"));
        const QJsonObject unknown = exchange(client, QStringLiteral(R"({"type":"voar"})"));
        QCOMPARE(unknown.value(QStringLiteral("code")).toString(), QStringLiteral("unknown_type"));
        QCOMPARE(exchange(client, QStringLiteral(R"({"type":"ping"})")).value(QStringLiteral("type")).toString(),
                 QStringLiteral("pong"));
        QVERIFY(client->isValid());
    }

    void operatorDisconnectsAClient()
    {
        QWebSocket *client = authenticatedClient();
        QSignalSpy gone(webSocket, &WebSocketApiServer::clientDisconnected);
        QSignalSpy disconnected(client, &QWebSocket::disconnected);
        QVERIFY(webSocket->disconnectClient(webSocket->clients().first().id));
        QVERIFY(disconnected.wait(WaitMs));
        QCOMPARE(int(client->closeCode()), ApiProtocol::CloseDisconnected);
        QTRY_COMPARE(gone.size(), 1);
        QVERIFY(webSocket->clients().isEmpty());
        QVERIFY(!webSocket->disconnectClient(12345));
    }

    void newTokenDropsEveryone()
    {
        QWebSocket *client = authenticatedClient();
        QSignalSpy disconnected(client, &QWebSocket::disconnected);
        token->regenerate();
        webSocket->disconnectAll();
        QVERIFY(disconnected.wait(WaitMs));
        QCOMPARE(int(client->closeCode()), ApiProtocol::CloseUnauthorized);
    }

    // Bug: o servidor fechava, mas um cliente que ignorava o close ainda executava funções (com
    // o token vazado já trocado) até ser derrubado 1 s depois.
    void droppedClientCannotRunFunctions_data()
    {
        QTest::addColumn<bool>("byOperator");
        QTest::newRow("token trocado") << false;
        QTest::newRow("Desconectar") << true;
    }

    void droppedClientCannotRunFunctions()
    {
        QFETCH(bool, byOperator);
        RawWebSocket raw;
        QVERIFY(raw.open(quint16(webSocket->port())));
        QVERIFY(raw.hello(token->value()));
        QSignalSpy gone(webSocket, &WebSocketApiServer::clientDisconnected);
        if (byOperator) {
            QVERIFY(webSocket->disconnectClient(webSocket->clients().first().id));
        } else {
            token->regenerate();
            webSocket->disconnectAll();
        }
        QCOMPARE(gone.size(), 1); // sai da lista na hora
        QVERIFY(webSocket->clients().isEmpty());
        raw.sendText(R"({"type":"function","id":"1","name":"CutDirect","params":{"input":3}})");
        QTest::qWait(200);
        QCOMPARE(switcher->programId(), 1);
        QCOMPARE(gone.size(), 1); // e não sai de novo quando o socket fecha
    }

    // Bug: só o tamanho da mensagem era limitado; o Qt juntava o frame inteiro (200 MB) antes.
    void hugeFrameIsRefusedByItsHeader()
    {
        RawWebSocket raw;
        QVERIFY(raw.open(quint16(webSocket->port())));
        raw.sendFrame(RawWebSocket::TextOpcode, QByteArray(), 200ull * 1024 * 1024);
        QCOMPARE(closeCodeOf(raw.waitFrame(RawWebSocket::CloseOpcode)), int(QWebSocketProtocol::CloseCodeTooMuchData));
    }

    // Antes do hello o limite é pequeno; depois, MaxMessageBytes.
    void helloSizedLimitOnlyBeforeHello()
    {
        RawWebSocket raw;
        QVERIFY(raw.open(quint16(webSocket->port())));
        QVERIFY(raw.hello(token->value()));
        const QByteArray padding(WebSocketApiServer::MaxHelloBytes * 2, 'x');
        raw.sendText(R"({"type":"ping","id":")" + padding + R"("})");
        QVERIFY(raw.waitFrame(RawWebSocket::TextOpcode).payload.contains("pong"));
    }

    // Bug: as 32 vagas contavam conexões sem hello; estranhos sem token trancavam todo mundo.
    void strangersWithoutHelloDoNotLockOutClients()
    {
        for (int i = 0; i < WebSocketApiServer::MaxClients; ++i)
            connectClient();
        QWebSocket *client = authenticatedClient(QStringLiteral("Stream Deck"));
        QVERIFY(client->isValid());
        QCOMPARE(webSocket->clients().size(), 1);
    }

    // Bug: quem sumia sem fechar (Wi-Fi, bateria) ficava na lista para sempre.
    void clientThatStopsAnsweringPingsIsDropped()
    {
        webSocket->setPingInterval(50);
        QWebSocket *alive = authenticatedClient(QStringLiteral("Vivo")); // o QWebSocket responde ao ping
        RawWebSocket silent;                                              // este não
        QVERIFY(silent.open(quint16(webSocket->port())));
        QVERIFY(silent.hello(token->value()));
        QCOMPARE(webSocket->clients().size(), 2);
        QTRY_COMPARE_WITH_TIMEOUT(webSocket->clients().size(), 1, WaitMs);
        QTest::qWait(300);
        QVERIFY(alive->isValid());
        QCOMPARE(webSocket->clients().first().name, QStringLiteral("Vivo"));
    }

    // O nome vazio vai para a tela, que mostra "Sem nome" no idioma atual.
    void helloWithoutClientNameKeepsItEmpty()
    {
        QWebSocket *client = connectClient();
        const QJsonObject reply
            = exchange(client, compact({{QStringLiteral("type"), QStringLiteral("hello")}, {QStringLiteral("token"), token->value()}}));
        QVERIFY(reply.value(QStringLiteral("ok")).toBool());
        QVERIFY(webSocket->clients().first().name.isEmpty());
    }

    void objectAsInputIsRefusedOverTheWire()
    {
        QWebSocket *client = authenticatedClient();
        const QJsonObject reply
            = exchange(client, QStringLiteral(R"({"type":"function","id":"3","name":"Cut","params":{"input":{"id":3}}})"));
        QCOMPARE(reply.value(QStringLiteral("code")).toString(), QStringLiteral("invalid_params"));
        QCOMPARE(switcher->programId(), 1);
    }

    void portInUseIsReported()
    {
        WebSocketApiServer other({protocol, state, token});
        QCOMPARE(other.listen(webSocket->port()).kind, ListenOutcome::Kind::PortInUse);
        QVERIFY(!other.isListening());
    }

    void httpWithoutTokenIs401()
    {
        QNetworkReply *reply = get(QStringLiteral("/api/v1/function?name=Cut"));
        QCOMPARE(status(reply), 401);
        QCOMPARE(QJsonDocument::fromJson(reply->readAll()).object().value(QStringLiteral("ok")).toBool(true), false);
        QCOMPARE(switcher->programId(), 1);
        QCOMPARE(status(get(QStringLiteral("/api/v1/state?token=stk_errado"))), 401);
    }

    void httpTokenByBearer()
    {
        QNetworkReply *reply = get(QStringLiteral("/api/v1/function?name=Cut&input=2"), token->value().toUtf8());
        QCOMPARE(status(reply), 200);
        QCOMPARE(QJsonDocument::fromJson(reply->readAll()).object().value(QStringLiteral("ok")).toBool(), true);
        QCOMPARE(switcher->programId(), 2);
    }

    // O esquema do Authorization não diferencia maiúsculas (RFC 7235).
    void httpBearerSchemeIgnoresCase()
    {
        QNetworkRequest request(httpUrl(QStringLiteral("/api/v1/state")));
        request.setRawHeader("Authorization", "bearer  " + token->value().toUtf8());
        QNetworkReply *reply = network->get(request);
        QSignalSpy finished(reply, &QNetworkReply::finished);
        QVERIFY(finished.wait(WaitMs));
        QCOMPARE(status(reply), 200);
    }

    void httpOtherMethodsAre405()
    {
        QNetworkRequest request(httpUrl(QStringLiteral("/api/v1/function?name=Cut")));
        request.setRawHeader("Authorization", "Bearer " + token->value().toUtf8());
        QNetworkReply *reply = network->deleteResource(request);
        QSignalSpy finished(reply, &QNetworkReply::finished);
        QVERIFY(finished.wait(WaitMs));
        QCOMPARE(status(reply), 405);
        QCOMPARE(QJsonDocument::fromJson(reply->readAll()).object().value(QStringLiteral("ok")).toBool(true), false);
        QCOMPARE(switcher->programId(), 1);
    }

    // Bug: input= vazio virava "sem input" e o Cut levava o preview ao ar.
    void httpEmptyInputIs400()
    {
        QNetworkReply *reply = get(QStringLiteral("/api/v1/function?name=Cut&input=&token=%1").arg(token->value()));
        QCOMPARE(status(reply), 400);
        QCOMPARE(switcher->programId(), 1);
    }

    void httpTokenByQuery()
    {
        const QString url = QStringLiteral("/api/v1/function?Function=x&name=PreviewInput&Input=C%C3%A2mera+Coral&token=%1")
                                .arg(token->value());
        QCOMPARE(status(get(url)), 200);
        QCOMPARE(switcher->previewId(), 3);
    }

    void httpState()
    {
        QNetworkReply *reply = get(QStringLiteral("/api/v1/state?token=%1").arg(token->value()));
        QCOMPARE(status(reply), 200);
        const QJsonObject json = QJsonDocument::fromJson(reply->readAll()).object();
        QCOMPARE(json.value(QStringLiteral("preview")).toObject().value(QStringLiteral("id")).toInt(), 4);
        QVERIFY(reply->rawHeader("Access-Control-Allow-Origin").isEmpty());
    }

    void httpFailedFunctionIs400()
    {
        QNetworkReply *reply = get(QStringLiteral("/api/v1/function?name=Explode&token=%1").arg(token->value()));
        QCOMPARE(status(reply), 400);
        const QJsonObject json = QJsonDocument::fromJson(reply->readAll()).object();
        QCOMPARE(json.value(QStringLiteral("ok")).toBool(true), false);
        QVERIFY(json.value(QStringLiteral("error")).toString().contains(QStringLiteral("Explode")));
    }

    void httpPostWithFormBody()
    {
        QNetworkRequest request(httpUrl(QStringLiteral("/api/v1/function")));
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));
        request.setRawHeader("Authorization", "Bearer " + token->value().toUtf8());
        QNetworkReply *reply = network->post(request, "name=CutDirect&input=5");
        QSignalSpy finished(reply, &QNetworkReply::finished);
        QVERIFY(finished.wait(WaitMs));
        QCOMPARE(status(reply), 200);
        QCOMPARE(switcher->programId(), 5);
    }

    void httpUnknownPathIs404()
    {
        QCOMPARE(status(get(QStringLiteral("/api/v2/qualquer"), token->value().toUtf8())), 404);
    }
};

QTEST_MAIN(TestApiServers)
#include "tst_apiservers.moc"
