#include "ApiTestRig.h"
#include "RawWebSocket.h"

#include <QJsonDocument>
#include <QTest>

using namespace fourclip;
using fourclip::test::ApiTestRig;
using fourclip::test::RawWebSocket;
using fourclip::test::closeCodeOf;

// Os servidores de verdade, por loopback: WebSocket (hello, token, funções, eventos, erros) e
// HTTP (token por cabeçalho ou URL, state, funções). Porta 0: o sistema escolhe uma livre.
class TestApiServers : public QObject
{
    Q_OBJECT

private:
    ApiTestRig *rig = nullptr;

private slots:
    void init()
    {
        rig = new ApiTestRig;
        QVERIFY(rig->webSocket->isListening());
        QVERIFY(rig->http->isListening());
    }

    void cleanup() { delete rig; }

    void tokenIsRandomAndComparedExactly()
    {
        const QString first = rig->token->value();
        QVERIFY(first.startsWith(QStringLiteral("stk_")));
        QVERIFY(first.size() > 40);
        QVERIFY(rig->token->matches(first));
        QVERIFY(!rig->token->matches(first.chopped(1)));
        QVERIFY(!rig->token->matches(QString()));
        QVERIFY(rig->token->masked().startsWith(first.left(8)));
        QVERIFY(!rig->token->masked().contains(first.mid(8)));
        QVERIFY(rig->token->regenerate() != first);
        QCOMPARE(ApiToken(&rig->secrets).value(), rig->token->value()); // guardado no cofre
    }

    void helloWithoutTokenCloses()
    {
        QWebSocket *client = rig->connectClient();
        QCOMPARE(rig->closeCodeAfter(client, QStringLiteral(R"({"type":"hello","client":"x"})")),
                 ApiProtocol::CloseUnauthorized);
        QVERIFY(rig->webSocket->clients().isEmpty());
    }

    void wrongTokenCloses()
    {
        QWebSocket *client = rig->connectClient();
        QCOMPARE(rig->closeCodeAfter(client, QStringLiteral(R"({"type":"hello","token":"stk_errado"})")),
                 ApiProtocol::CloseUnauthorized);
    }

    void anythingBeforeHelloCloses()
    {
        QWebSocket *client = rig->connectClient();
        QCOMPARE(rig->closeCodeAfter(client, QStringLiteral(R"({"type":"state","id":"1"})")),
                 ApiProtocol::CloseUnauthorized);
    }

    void silentClientClosesAfterTimeout()
    {
        rig->webSocket->setHelloTimeout(50);
        QWebSocket *client = rig->connectClient();
        QCOMPARE(rig->closeCodeAfter(client, QString()), ApiProtocol::CloseUnauthorized);
    }

    void functionRunsAndAnswersWithTheSameId()
    {
        QSignalSpy connected(rig->webSocket, &WebSocketApiServer::clientConnected);
        QWebSocket *client = rig->authenticatedClient(QStringLiteral("Stream Deck"));
        QCOMPARE(connected.size(), 1);
        QCOMPARE(rig->webSocket->clients().size(), 1);
        QCOMPARE(rig->webSocket->clients().first().name, QStringLiteral("Stream Deck"));
        QCOMPARE(rig->webSocket->clients().first().address, QStringLiteral("127.0.0.1"));

        const QJsonObject reply
            = rig->exchange(client, QStringLiteral(R"({"type":"function","id":"7","name":"CutDirect","params":{"input":3}})"));
        QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("result"));
        QCOMPARE(reply.value(QStringLiteral("id")).toString(), QStringLiteral("7"));
        QVERIFY(reply.value(QStringLiteral("ok")).toBool());
        QCOMPARE(rig->switcher->programId(), 3);
    }

    void failedFunctionAnswersWithError()
    {
        QWebSocket *client = rig->authenticatedClient();
        const QJsonObject reply
            = rig->exchange(client, QStringLiteral(R"({"type":"function","id":1,"name":"PreviewInput","params":{"input":"99"}})"));
        QCOMPARE(reply.value(QStringLiteral("ok")).toBool(), false);
        QVERIFY(!reply.value(QStringLiteral("error")).toString().isEmpty());
    }

    void stateIsSentOnRequest()
    {
        QWebSocket *client = rig->authenticatedClient();
        const QJsonObject reply = rig->exchange(client, QStringLiteral(R"({"type":"state","id":"8"})"));
        QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("state"));
        QCOMPARE(reply.value(QStringLiteral("state")).toObject().value(QStringLiteral("program")).toObject().value(QStringLiteral("id")).toInt(), 1);
    }

    void eventsReachAuthenticatedClients()
    {
        QWebSocket *client = rig->authenticatedClient();
        QWebSocket *stranger = rig->connectClient(); // sem hello: não recebe eventos
        QSignalSpy strangerReceived(stranger, &QWebSocket::textMessageReceived);
        QSignalSpy received(client, &QWebSocket::textMessageReceived);
        rig->switcher->selectPreview(2);
        QVERIFY(received.wait(ApiTestRig::WaitMs));
        const QJsonObject event = rig->parse(received.first().first().toString());
        QCOMPARE(event.value(QStringLiteral("type")).toString(), QStringLiteral("event"));
        QCOMPARE(event.value(QStringLiteral("event")).toString(), QStringLiteral("preview"));
        QCOMPARE(event.value(QStringLiteral("data")).toObject().value(QStringLiteral("input")).toObject().value(QStringLiteral("id")).toInt(), 2);
        QTest::qWait(50);
        QVERIFY(strangerReceived.isEmpty());
    }

    void invalidJsonAnswersErrorAndKeepsConnection()
    {
        QWebSocket *client = rig->authenticatedClient();
        const QJsonObject reply = rig->exchange(client, QStringLiteral("isto não é json"));
        QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("error"));
        QCOMPARE(reply.value(QStringLiteral("code")).toString(), QStringLiteral("invalid_json"));
        const QJsonObject unknown = rig->exchange(client, QStringLiteral(R"({"type":"voar"})"));
        QCOMPARE(unknown.value(QStringLiteral("code")).toString(), QStringLiteral("unknown_type"));
        QCOMPARE(rig->exchange(client, QStringLiteral(R"({"type":"ping"})")).value(QStringLiteral("type")).toString(),
                 QStringLiteral("pong"));
        QVERIFY(client->isValid());
    }

    void operatorDisconnectsAClient()
    {
        QWebSocket *client = rig->authenticatedClient();
        QSignalSpy gone(rig->webSocket, &WebSocketApiServer::clientDisconnected);
        QSignalSpy disconnected(client, &QWebSocket::disconnected);
        QVERIFY(rig->webSocket->disconnectClient(rig->webSocket->clients().first().id));
        QVERIFY(disconnected.wait(ApiTestRig::WaitMs));
        QCOMPARE(int(client->closeCode()), ApiProtocol::CloseDisconnected);
        QTRY_COMPARE(gone.size(), 1);
        QVERIFY(rig->webSocket->clients().isEmpty());
        QVERIFY(!rig->webSocket->disconnectClient(12345));
    }

    void newTokenDropsEveryone()
    {
        QWebSocket *client = rig->authenticatedClient();
        QSignalSpy disconnected(client, &QWebSocket::disconnected);
        rig->token->regenerate();
        rig->webSocket->disconnectToken(ApiPrincipalTokenId);
        QVERIFY(disconnected.wait(ApiTestRig::WaitMs));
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
        QVERIFY(raw.open(quint16(rig->webSocket->port())));
        QVERIFY(raw.hello(rig->token->value()));
        QSignalSpy gone(rig->webSocket, &WebSocketApiServer::clientDisconnected);
        if (byOperator) {
            QVERIFY(rig->webSocket->disconnectClient(rig->webSocket->clients().first().id));
        } else {
            rig->token->regenerate();
            rig->webSocket->disconnectToken(ApiPrincipalTokenId);
        }
        QCOMPARE(gone.size(), 1); // sai da lista na hora
        QVERIFY(rig->webSocket->clients().isEmpty());
        raw.sendText(R"({"type":"function","id":"1","name":"CutDirect","params":{"input":3}})");
        QTest::qWait(200);
        QCOMPARE(rig->switcher->programId(), 1);
        QCOMPARE(gone.size(), 1); // e não sai de novo quando o socket fecha
    }

    // Bug: só o tamanho da mensagem era limitado; o Qt juntava o frame inteiro (200 MB) antes.
    void hugeFrameIsRefusedByItsHeader()
    {
        RawWebSocket raw;
        QVERIFY(raw.open(quint16(rig->webSocket->port())));
        raw.sendFrame(RawWebSocket::TextOpcode, QByteArray(), 200ull * 1024 * 1024);
        QCOMPARE(closeCodeOf(raw.waitFrame(RawWebSocket::CloseOpcode)), int(QWebSocketProtocol::CloseCodeTooMuchData));
    }

    // Antes do hello o limite é pequeno; depois, MaxMessageBytes.
    void helloSizedLimitOnlyBeforeHello()
    {
        RawWebSocket raw;
        QVERIFY(raw.open(quint16(rig->webSocket->port())));
        QVERIFY(raw.hello(rig->token->value()));
        const QByteArray padding(WebSocketApiServer::MaxHelloBytes * 2, 'x');
        raw.sendText(R"({"type":"ping","id":")" + padding + R"("})");
        QVERIFY(raw.waitFrame(RawWebSocket::TextOpcode).payload.contains("pong"));
    }

    // Bug: as 32 vagas contavam conexões sem hello; estranhos sem token trancavam todo mundo.
    void strangersWithoutHelloDoNotLockOutClients()
    {
        for (int i = 0; i < WebSocketApiServer::MaxClients; ++i)
            rig->connectClient();
        QWebSocket *client = rig->authenticatedClient(QStringLiteral("Stream Deck"));
        QVERIFY(client->isValid());
        QCOMPARE(rig->webSocket->clients().size(), 1);
    }

    // Bug: quem sumia sem fechar (Wi-Fi, bateria) ficava na lista para sempre.
    void clientThatStopsAnsweringPingsIsDropped()
    {
        // 250 ms: com a máquina carregada (outro build), 50 ms não dava tempo ao QWebSocket de
        // responder e o teste derrubava o cliente vivo.
        rig->webSocket->setPingInterval(250);
        QWebSocket *alive = rig->authenticatedClient(QStringLiteral("Vivo")); // o QWebSocket responde ao ping
        RawWebSocket silent;                                              // este não
        QVERIFY(silent.open(quint16(rig->webSocket->port())));
        QVERIFY(silent.hello(rig->token->value()));
        QCOMPARE(rig->webSocket->clients().size(), 2);
        QTRY_COMPARE_WITH_TIMEOUT(rig->webSocket->clients().size(), 1, ApiTestRig::WaitMs);
        QTest::qWait(600);
        QVERIFY(alive->isValid());
        QCOMPARE(rig->webSocket->clients().first().name, QStringLiteral("Vivo"));
    }

    // O nome vazio vai para a tela, que mostra "Sem nome" no idioma atual.
    void helloWithoutClientNameKeepsItEmpty()
    {
        QWebSocket *client = rig->connectClient();
        const QJsonObject reply
            = rig->exchange(client, rig->compact({{QStringLiteral("type"), QStringLiteral("hello")}, {QStringLiteral("token"), rig->token->value()}}));
        QVERIFY(reply.value(QStringLiteral("ok")).toBool());
        QVERIFY(rig->webSocket->clients().first().name.isEmpty());
    }

    void objectAsInputIsRefusedOverTheWire()
    {
        QWebSocket *client = rig->authenticatedClient();
        const QJsonObject reply
            = rig->exchange(client, QStringLiteral(R"({"type":"function","id":"3","name":"Cut","params":{"input":{"id":3}}})"));
        QCOMPARE(reply.value(QStringLiteral("code")).toString(), QStringLiteral("invalid_params"));
        QCOMPARE(rig->switcher->programId(), 1);
    }

    void portInUseIsReported()
    {
        WebSocketApiServer other({rig->protocol.get(), rig->state, rig->tokens, rig->pairing});
        QCOMPARE(other.listen(rig->webSocket->port()).kind, ListenOutcome::Kind::PortInUse);
        QVERIFY(!other.isListening());
    }

    void httpWithoutTokenIs401()
    {
        QNetworkReply *reply = rig->get(QStringLiteral("/api/v1/function?name=Cut"));
        QCOMPARE(rig->status(reply), 401);
        QCOMPARE(QJsonDocument::fromJson(reply->readAll()).object().value(QStringLiteral("ok")).toBool(true), false);
        QCOMPARE(rig->switcher->programId(), 1);
        QCOMPARE(rig->status(rig->get(QStringLiteral("/api/v1/state?token=stk_errado"))), 401);
    }

    void httpTokenByBearer()
    {
        QNetworkReply *reply = rig->get(QStringLiteral("/api/v1/function?name=Cut&input=2"), rig->token->value());
        QCOMPARE(rig->status(reply), 200);
        QCOMPARE(QJsonDocument::fromJson(reply->readAll()).object().value(QStringLiteral("ok")).toBool(), true);
        QCOMPARE(rig->switcher->programId(), 2);
    }

    // O esquema do Authorization não diferencia maiúsculas (RFC 7235).
    void httpBearerSchemeIgnoresCase()
    {
        QNetworkRequest request(rig->httpUrl(QStringLiteral("/api/v1/state")));
        request.setRawHeader("Authorization", "bearer  " + rig->token->value().toUtf8());
        QNetworkReply *reply = rig->network->get(request);
        QSignalSpy finished(reply, &QNetworkReply::finished);
        QVERIFY(finished.wait(ApiTestRig::WaitMs));
        QCOMPARE(rig->status(reply), 200);
    }

    void httpOtherMethodsAre405()
    {
        QNetworkRequest request(rig->httpUrl(QStringLiteral("/api/v1/function?name=Cut")));
        request.setRawHeader("Authorization", "Bearer " + rig->token->value().toUtf8());
        QNetworkReply *reply = rig->network->deleteResource(request);
        QSignalSpy finished(reply, &QNetworkReply::finished);
        QVERIFY(finished.wait(ApiTestRig::WaitMs));
        QCOMPARE(rig->status(reply), 405);
        QCOMPARE(QJsonDocument::fromJson(reply->readAll()).object().value(QStringLiteral("ok")).toBool(true), false);
        QCOMPARE(rig->switcher->programId(), 1);
    }

    // Bug: input= vazio virava "sem input" e o Cut levava o preview ao ar.
    void httpEmptyInputIs400()
    {
        QNetworkReply *reply = rig->get(QStringLiteral("/api/v1/function?name=Cut&input=&token=%1").arg(rig->token->value()));
        QCOMPARE(rig->status(reply), 400);
        QCOMPARE(rig->switcher->programId(), 1);
    }

    void httpTokenByQuery()
    {
        const QString url = QStringLiteral("/api/v1/function?Function=x&name=PreviewInput&Input=C%C3%A2mera+Coral&token=%1")
                                .arg(rig->token->value());
        QCOMPARE(rig->status(rig->get(url)), 200);
        QCOMPARE(rig->switcher->previewId(), 3);
    }

    void httpState()
    {
        QNetworkReply *reply = rig->get(QStringLiteral("/api/v1/state?token=%1").arg(rig->token->value()));
        QCOMPARE(rig->status(reply), 200);
        const QJsonObject json = QJsonDocument::fromJson(reply->readAll()).object();
        QCOMPARE(json.value(QStringLiteral("preview")).toObject().value(QStringLiteral("id")).toInt(), 4);
        QVERIFY(reply->rawHeader("Access-Control-Allow-Origin").isEmpty());
    }

    void httpFailedFunctionIs400()
    {
        QNetworkReply *reply = rig->get(QStringLiteral("/api/v1/function?name=Explode&token=%1").arg(rig->token->value()));
        QCOMPARE(rig->status(reply), 400);
        const QJsonObject json = QJsonDocument::fromJson(reply->readAll()).object();
        QCOMPARE(json.value(QStringLiteral("ok")).toBool(true), false);
        QVERIFY(json.value(QStringLiteral("error")).toString().contains(QStringLiteral("Explode")));
    }

    void httpPostWithFormBody()
    {
        QNetworkRequest request(rig->httpUrl(QStringLiteral("/api/v1/function")));
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));
        request.setRawHeader("Authorization", "Bearer " + rig->token->value().toUtf8());
        QNetworkReply *reply = rig->network->post(request, "name=CutDirect&input=5");
        QSignalSpy finished(reply, &QNetworkReply::finished);
        QVERIFY(finished.wait(ApiTestRig::WaitMs));
        QCOMPARE(rig->status(reply), 200);
        QCOMPARE(rig->switcher->programId(), 5);
    }

    void httpUnknownPathIs404()
    {
        QCOMPARE(rig->status(rig->get(QStringLiteral("/api/v2/qualquer"), rig->token->value())), 404);
    }
};

QTEST_MAIN(TestApiServers)
#include "tst_apiservers.moc"
