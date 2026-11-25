#include "ApiTestRig.h"

#include <QJsonArray>
#include <QTest>

using namespace fourclip;
using fourclip::test::ApiTestRig;

// Permissões por token: cada função exige a sua (tabela do ApiFunctions), o state exige Leitura,
// e o WebSocket e o HTTP conferem antes de executar, com as permissões do token na hora.
class TestApiPermissions : public QObject
{
    Q_OBJECT

private:
    ApiTestRig *rig = nullptr;

private slots:
    void init() { rig = new ApiTestRig; QVERIFY(rig->webSocket->isListening() && rig->http->isListening()); }
    void cleanup() { delete rig; }

    // Cada função declara a permissão que exige; nenhuma fica de fora.
    void everyFunctionDeclaresItsPermission_data()
    {
        QTest::addColumn<QString>("function");
        QTest::addColumn<int>("permission");
        const int switching = int(ApiPermission::Inputs);
        const int broadcast = int(ApiPermission::Broadcast);
        QTest::newRow("Cut") << QStringLiteral("Cut") << switching;
        QTest::newRow("PreviewInput") << QStringLiteral("previewinput") << switching;
        QTest::newRow("OverlayInput3Out") << QStringLiteral("OverlayInput3Out") << switching;
        QTest::newRow("FadeToBlack") << QStringLiteral("FadeToBlack") << switching;
        QTest::newRow("NextItem") << QStringLiteral("NextItem") << switching;
        QTest::newRow("HymnNext") << QStringLiteral("HymnNext") << switching;
        QTest::newRow("HymnQueueAdd") << QStringLiteral("HymnQueueAdd") << switching;
        QTest::newRow("PluginAction") << QStringLiteral("PluginAction") << switching;
        QTest::newRow("StartStreaming") << QStringLiteral("StartStreaming") << broadcast;
        QTest::newRow("StopRecording") << QStringLiteral("StopRecording") << broadcast;
    }

    void everyFunctionDeclaresItsPermission()
    {
        QFETCH(QString, function);
        QFETCH(int, permission);
        QCOMPARE(int(*rig->functions->permissionOf(function)), permission);
        for (const QString &name : rig->functions->names())
            QVERIFY2(rig->functions->permissionOf(name).has_value(), qPrintable(name));
        QVERIFY(!rig->functions->permissionOf(QStringLiteral("Voar")));
    }

    void functionWithoutPermissionIsForbiddenAndDoesNothing()
    {
        const ApiParams params{{QStringLiteral("input"), QStringLiteral("3")}};
        const ApiResult cut = rig->functions->execute(QStringLiteral("CutDirect"), params, ApiPermission::Read | ApiPermission::Broadcast);
        QVERIFY(!cut.ok);
        QVERIFY(cut.isForbidden());
        QCOMPARE(cut.toJson().value(QStringLiteral("code")).toString(), QStringLiteral("forbidden"));
        QCOMPARE(rig->switcher->programId(), 1);

        const ApiResult stream = rig->functions->execute(QStringLiteral("StartStreaming"), {}, ApiPermission::Inputs);
        QVERIFY(stream.isForbidden());
        QVERIFY(!rig->output->streaming());

        QVERIFY(rig->functions->execute(QStringLiteral("CutDirect"), params, ApiPermission::Inputs).ok);
        QCOMPARE(rig->switcher->programId(), 3);
        // Função que não existe continua "desconhecida", com ou sem permissão.
        QVERIFY(!rig->functions->execute(QStringLiteral("Voar"), {}, {}).isForbidden());
    }

    void protocolChecksPermissionsPerMessage()
    {
                const QJsonObject result
            = rig->protocol->reply(R"({"type":"function","id":"1","name":"Cut"})", ApiPermissions(ApiPermission::Read));
        QCOMPARE(result.value(QStringLiteral("type")).toString(), QStringLiteral("result"));
        QCOMPARE(result.value(QStringLiteral("ok")).toBool(true), false);
        QCOMPARE(result.value(QStringLiteral("code")).toString(), QStringLiteral("forbidden"));
        QCOMPARE(result.value(QStringLiteral("id")).toString(), QStringLiteral("1"));
        QCOMPARE(rig->switcher->programId(), 1);

        const QJsonObject denied = rig->protocol->reply(R"({"type":"state","id":"2"})", ApiPermissions(ApiPermission::Inputs));
        QCOMPARE(denied.value(QStringLiteral("type")).toString(), QStringLiteral("error"));
        QCOMPARE(denied.value(QStringLiteral("code")).toString(), QStringLiteral("forbidden"));
        QVERIFY(!denied.contains(QStringLiteral("state")));

        QCOMPARE(rig->protocol->reply(R"({"type":"ping"})", {}).value(QStringLiteral("type")).toString(), QStringLiteral("pong"));
    }

    void helloAndPairedRepliesListPermissions()
    {
        const QJsonObject hello = ApiProtocol::helloReply(QStringLiteral("h"), mobileAppPermissions());
        QCOMPARE(hello.value(QStringLiteral("permissions")).toArray().toVariantList(),
                 (QVariantList{QStringLiteral("read"), QStringLiteral("inputs"), QStringLiteral("audio")}));
        const QJsonObject paired = ApiProtocol::pairedReply({}, QStringLiteral("stk_x"), ApiPermission::Read);
        QCOMPARE(paired.value(QStringLiteral("type")).toString(), QStringLiteral("paired"));
        QCOMPARE(paired.value(QStringLiteral("token")).toString(), QStringLiteral("stk_x"));
        QCOMPARE(paired.value(QStringLiteral("permissions")).toArray().size(), 1);
        const ApiProtocol::Greeting pair = ApiProtocol::parseGreeting(R"({"type":"pair","code":"123 456","client":" iPhone "})");
        QCOMPARE(pair.kind, ApiProtocol::Greeting::Kind::Pair);
        QCOMPARE(pair.code, QStringLiteral("123 456"));
        QCOMPARE(pair.client, QStringLiteral("iPhone"));
        QCOMPARE(ApiProtocol::parseGreeting(R"({"type":"state"})").kind, ApiProtocol::Greeting::Kind::Other);
    }

    void extraTokenSaysHelloWithItsPermissions()
    {
        const QString deck = rig->tokens->issue(QStringLiteral("Stream Deck"), ApiPermission::Inputs);
        QWebSocket *client = rig->connectClient();
        const QJsonObject reply = rig->exchange(client, rig->hello(deck, QStringLiteral("Deck XL")));
        QVERIFY(reply.value(QStringLiteral("ok")).toBool());
        QCOMPARE(reply.value(QStringLiteral("permissions")).toArray().toVariantList(), QVariantList{QStringLiteral("inputs")});
        QCOMPARE(rig->webSocket->clients().first().tokenName, QStringLiteral("Stream Deck"));
        QCOMPARE(rig->webSocket->clients().first().tokenId, rig->tokens->tokens().first().id);
        QCOMPARE(rig->tokens->tokens().first().lastUsedAt, rig->now);

        QWebSocket *main = rig->authenticatedClient(QStringLiteral("Principal"));
        Q_UNUSED(main);
        QCOMPARE(rig->webSocket->clients().at(1).tokenId, ApiPrincipalTokenId);
        QVERIFY(rig->webSocket->clients().at(1).tokenName.isEmpty());
    }

    // Sem a permissão: erro forbidden, nada roda e a conexão continua.
    void functionWithoutPermissionIsForbiddenOverWebSocket()
    {
        const QString hymnal = rig->tokens->issue(QStringLiteral("Meu Hinário"), ApiPermission::Read);
        QWebSocket *client = rig->authenticatedClient(QStringLiteral("Hinário"), hymnal);
        const QJsonObject reply
            = rig->exchange(client, QStringLiteral(R"({"type":"function","id":"5","name":"CutDirect","params":{"input":3}})"));
        QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("result"));
        QCOMPARE(reply.value(QStringLiteral("ok")).toBool(true), false);
        QCOMPARE(reply.value(QStringLiteral("code")).toString(), QStringLiteral("forbidden"));
        QCOMPARE(rig->switcher->programId(), 1);
        QCOMPARE(rig->exchange(client, QStringLiteral(R"({"type":"state"})")).value(QStringLiteral("type")).toString(),
                 QStringLiteral("state"));
        QVERIFY(client->isValid());
    }

    void tokenWithoutReadGetsNoStateNorEvents()
    {
        const QString deck = rig->tokens->issue(QStringLiteral("Stream Deck"), ApiPermission::Inputs);
        QWebSocket *client = rig->authenticatedClient(QStringLiteral("Deck"), deck);
        const QJsonObject denied = rig->exchange(client, QStringLiteral(R"({"type":"state","id":"s"})"));
        QCOMPARE(denied.value(QStringLiteral("type")).toString(), QStringLiteral("error"));
        QCOMPARE(denied.value(QStringLiteral("code")).toString(), QStringLiteral("forbidden"));

        QSignalSpy received(client, &QWebSocket::textMessageReceived);
        const QJsonObject result
            = rig->exchange(client, QStringLiteral(R"({"type":"function","id":"1","name":"PreviewInput","params":{"input":2}})"));
        QVERIFY(result.value(QStringLiteral("ok")).toBool());
        QTest::qWait(50);
        for (const QList<QVariant> &message : received)
            QVERIFY(!message.first().toString().contains(QStringLiteral("\"event\"")));
    }

    // Desmarcar uma coluna vale na hora para quem já está conectado.
    void permissionChangeAppliesToConnectedClients()
    {
        const QString deck = rig->tokens->issue(QStringLiteral("Stream Deck"), ApiPermission::Inputs | ApiPermission::Read);
        QWebSocket *client = rig->authenticatedClient(QStringLiteral("Deck"), deck);
        const QString id = rig->tokens->tokens().first().id;
        QVERIFY(rig->tokens->setPermission(id, QStringLiteral("inputs"), false));
        const QJsonObject reply
            = rig->exchange(client, QStringLiteral(R"({"type":"function","id":"1","name":"CutDirect","params":{"input":3}})"));
        QCOMPARE(reply.value(QStringLiteral("code")).toString(), QStringLiteral("forbidden"));
        QCOMPARE(rig->switcher->programId(), 1);
    }

    void disconnectTokenDropsOnlyThatTokensClients()
    {
        const QString deck = rig->tokens->issue(QStringLiteral("Stream Deck"), ApiPermission::Inputs);
        QWebSocket *withDeck = rig->authenticatedClient(QStringLiteral("Deck"), deck);
        QWebSocket *withMain = rig->authenticatedClient(QStringLiteral("Principal"));
        QSignalSpy disconnected(withDeck, &QWebSocket::disconnected);
        rig->webSocket->disconnectToken(rig->tokens->tokens().first().id);
        QVERIFY(disconnected.wait(ApiTestRig::WaitMs));
        QCOMPARE(int(withDeck->closeCode()), ApiProtocol::CloseUnauthorized);
        QCOMPARE(rig->webSocket->clients().size(), 1);
        QVERIFY(withMain->isValid());
    }

    void httpChecksTheTokensPermissions()
    {
        const QString hymnal = rig->tokens->issue(QStringLiteral("Meu Hinário"), ApiPermission::Read);
        QNetworkReply *cut = rig->get(QStringLiteral("/api/v1/function?name=CutDirect&input=3"), hymnal);
        QCOMPARE(rig->status(cut), 403);
        const QJsonObject body = QJsonDocument::fromJson(cut->readAll()).object();
        QCOMPARE(body.value(QStringLiteral("code")).toString(), QStringLiteral("forbidden"));
        QCOMPARE(rig->switcher->programId(), 1);
        QCOMPARE(rig->status(rig->get(QStringLiteral("/api/v1/state"), hymnal)), 200);

        const QString deck = rig->tokens->issue(QStringLiteral("Stream Deck"), ApiPermission::Inputs);
        QCOMPARE(rig->status(rig->get(QStringLiteral("/api/v1/state?token=%1").arg(deck))), 403);
        QCOMPARE(rig->status(rig->get(QStringLiteral("/api/v1/function?name=CutDirect&input=3"), deck)), 200);
        QCOMPARE(rig->switcher->programId(), 3);
    }
};

QTEST_MAIN(TestApiPermissions)
#include "tst_apipermissions.moc"
