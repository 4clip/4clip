#include "ApiChannel.h"
#include "ApiClientModel.h"
#include "ApiController.h"
#include "ApiTestRig.h"
#include "AudioModel.h"
#include "ObsWsAuth.h"
#include "ObsWsCodes.h"

#include <QJsonObject>
#include <QTcpServer>
#include <QTest>
#include <QTranslator>

using namespace fourclip;
using fourclip::test::ApiTestRig;

namespace {

// "Inglês" de mentira: o mesmo texto com um prefixo.
class PrefixTranslator final : public QTranslator
{
public:
    bool isEmpty() const override { return false; }
    QString translate(const char *, const char *sourceText, const char *, int) const override
    {
        return QStringLiteral("EN ") + QString::fromUtf8(sourceText);
    }
};

} // namespace

// App.api.obsWebSocket: o terceiro canal do ApiController (ligar, porta, status, portas
// distintas entre os três) e o caminho dos clientes obs-websocket até a lista de conectados,
// o desconectar e a revogação de tokens.
class TestApiObsWebSocketChannel : public QObject
{
    Q_OBJECT

private:
    ApiTestRig *rig = nullptr;
    AudioModel *audio = nullptr;
    ApiController *api = nullptr;

    ApiController *makeController()
    {
        return new ApiController({rig->settings.get(), &rig->secrets,
                                  {rig->inputs, rig->switcher, rig->overlays, rig->output, rig->media}, audio},
                                 rig);
    }

    // Uma porta livre agora (o sistema escolhe e a soltamos).
    static int freePort()
    {
        QTcpServer probe;
        probe.listen(QHostAddress::Any, 0);
        return probe.serverPort();
    }

    // Liga o WebSocket do 4clip e conecta um cliente com o token principal.
    QWebSocket *connectFourclip(const QString &name)
    {
        api->setWebSocketPort(freePort());
        api->setWebSocketEnabled(true);
        auto *client = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, rig);
        QSignalSpy connected(client, &QWebSocket::connected);
        client->open(QUrl(QStringLiteral("ws://127.0.0.1:%1").arg(api->webSocketPort())));
        if (connected.wait())
            client->sendTextMessage(ApiTestRig::compact({{QStringLiteral("type"), QStringLiteral("hello")},
                                                         {QStringLiteral("token"), api->token()},
                                                         {QStringLiteral("client"), name}}));
        return client;
    }

    // Conecta um cliente obs-websocket no canal e se identifica com esta senha. Devolve o
    // cliente depois do Identified (ou do fechamento, se a senha for recusada).
    QWebSocket *connectObs(const QString &password)
    {
        auto *client = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, rig);
        QSignalSpy received(client, &QWebSocket::textMessageReceived);
        client->open(QUrl(QStringLiteral("ws://127.0.0.1:%1").arg(api->obsWebSocket()->port())));
        if (!received.wait())
            return client;
        const QJsonObject hello = QJsonDocument::fromJson(received.first().first().toString().toUtf8()).object();
        const QJsonObject auth = hello.value(QStringLiteral("d")).toObject().value(QStringLiteral("authentication")).toObject();
        const QByteArray answer = ObsWsAuth::expected(password, auth.value(QStringLiteral("salt")).toString(),
                                                      auth.value(QStringLiteral("challenge")).toString());
        const QJsonObject identify{{QStringLiteral("op"), int(ObsWs::OpCode::Identify)},
                                   {QStringLiteral("d"), QJsonObject{{QStringLiteral("rpcVersion"), 1},
                                                                     {QStringLiteral("authentication"), QString::fromLatin1(answer)}}}};
        client->sendTextMessage(QString::fromUtf8(QJsonDocument(identify).toJson(QJsonDocument::Compact)));
        received.wait();
        return client;
    }

    void enableObs()
    {
        api->obsWebSocket()->setPort(freePort());
        api->obsWebSocket()->setEnabled(true);
    }

private slots:
    void init()
    {
        rig = new ApiTestRig;
        audio = new AudioModel(rig);
        api = makeController();
    }

    void cleanup()
    {
        delete api;
        delete rig;
    }

    void obsWebSocketStartsOffOnPort4455()
    {
        ApiChannel *obs = api->obsWebSocket();
        QVERIFY(!obs->enabled());
        QVERIFY(!obs->running());
        QCOMPARE(obs->port(), 4455);
        QCOMPARE(obs->defaultPort(), 4455);
        QCOMPARE(obs->status(), QStringLiteral("Desligado"));
        QVERIFY(obs->address().startsWith(QStringLiteral("ws://")));
        QVERIFY(obs->address().endsWith(QStringLiteral(":4455")));
    }

    void obsWebSocketSettingsPersist()
    {
        const int port = freePort();
        api->obsWebSocket()->setPort(port);
        api->obsWebSocket()->setEnabled(true);
        QVERIFY(api->obsWebSocket()->running());
        QCOMPARE(api->obsWebSocket()->status(), QStringLiteral("Ligado"));
        QCOMPARE(rig->settings->value(QStringLiteral("api/obsWebSocketPort")).toInt(), port);
        delete api;
        api = makeController();
        QVERIFY(api->obsWebSocket()->enabled());
        QCOMPARE(api->obsWebSocket()->port(), port);
        QVERIFY(api->obsWebSocket()->running());
    }

    void obsWebSocketChangesNotifyOnlyItsChannel()
    {
        QSignalSpy channelSettings(api->obsWebSocket(), &ApiChannel::settingsChanged);
        QSignalSpy channelAddress(api->obsWebSocket(), &ApiChannel::addressChanged);
        QSignalSpy webSocketStatus(api, &ApiController::webSocketStatusChanged);
        api->obsWebSocket()->setPort(freePort());
        QCOMPARE(channelSettings.size(), 1);
        QCOMPARE(channelAddress.size(), 1);
        QVERIFY(webSocketStatus.isEmpty());
        api->setHttpPort(5002);
        QCOMPARE(channelSettings.size(), 1); // a porta do HTTP não é deste canal
    }

    void threeServersNeverSharePorts()
    {
        QSignalSpy changed(api, &ApiController::settingsChanged);
        api->obsWebSocket()->setPort(api->webSocketPort());
        api->obsWebSocket()->setPort(api->httpPort());
        api->setWebSocketPort(4455);
        api->setHttpPort(4455);
        api->obsWebSocket()->setPort(80);
        QVERIFY(changed.isEmpty());
        QCOMPARE(api->obsWebSocket()->port(), 4455);
        QCOMPARE(api->webSocketPort(), 4600);
        QCOMPARE(api->httpPort(), 4601);
    }

    // Instalação de antes do obs-websocket com o WebSocket na 4455 (o padrão dele): quem já
    // existia fica com a porta, o obs-websocket vai para a próxima livre.
    void savedPortOfAnotherServerMovesTheObsWebSocket()
    {
        delete api;
        rig->settings->setValue(QStringLiteral("api/webSocketPort"), 4455);
        rig->settings->setValue(QStringLiteral("api/httpPort"), 4456);
        api = makeController();
        QCOMPARE(api->webSocketPort(), 4455);
        QCOMPARE(api->httpPort(), 4456);
        QCOMPARE(api->obsWebSocket()->port(), 4457);
        const ApiSettings same = ApiSettings::fromMap({{QStringLiteral("webSocketPort"), 5000},
                                                       {QStringLiteral("httpPort"), 5000},
                                                       {QStringLiteral("obsWebSocketPort"), 5000}});
        QCOMPARE(same.webSocketPort, 5000);
        QCOMPARE(same.httpPort, 5001);
        QCOMPARE(same.obsWebSocketPort, 5002);
        const ApiSettings top = ApiSettings::fromMap({{QStringLiteral("webSocketPort"), ApiSettings::MaxPort},
                                                      {QStringLiteral("obsWebSocketPort"), ApiSettings::MaxPort}});
        QCOMPARE(top.obsWebSocketPort, ApiSettings::MinPort);
    }

    void obsWebSocketPortInUseRetriesWhenAnotherChanges()
    {
        auto *blocker = new QTcpServer(this);
        QVERIFY(blocker->listen(QHostAddress::Any, 0));
        const int port = blocker->serverPort();
        if (port < ApiSettings::MinPort)
            QSKIP("o sistema deu uma porta abaixo de 1024");
        api->obsWebSocket()->setPort(port);
        api->obsWebSocket()->setEnabled(true);
        QVERIFY(!api->obsWebSocket()->running());
        QCOMPARE(api->obsWebSocket()->status(), QStringLiteral("Porta %1 em uso").arg(port));
        delete blocker;
        api->setHttpPort(freePort());
        QVERIFY(api->obsWebSocket()->running());
    }

    // Cada canal conta só quem entrou pelo seu protocolo; a lista mostra os dois.
    void obsClientsAppearWithTheirProtocolAndCanBeDisconnected()
    {
        enableObs();
        connectFourclip(QStringLiteral("4clip Remoto"));
        QTRY_COMPARE(api->clients()->count(), 1);
        QWebSocket *obs = connectObs(api->token());
        QTRY_COMPARE(api->clients()->count(), 2);
        QCOMPARE(api->obsWebSocket()->status(), QStringLiteral("Ligado · 1 conectado"));
        QCOMPARE(api->webSocketStatus(), QStringLiteral("Ligado · 1 conectado"));
        const QModelIndex row = api->clients()->index(1);
        QCOMPARE(row.data(ApiClientModel::ProtocolRole).toString(), ApiClientInfo::ObsWebSocketProtocol);
        QCOMPARE(api->clients()->index(0).data(ApiClientModel::ProtocolRole).toString(), ApiClientInfo::FourclipProtocol);
        QVERIFY(row.data(ApiClientModel::ClientIdRole) != api->clients()->index(0).data(ApiClientModel::ClientIdRole));

        QSignalSpy gone(obs, &QWebSocket::disconnected);
        api->disconnectClient(row.data(ApiClientModel::ClientIdRole).toInt());
        QVERIFY(gone.wait());
        QCOMPARE(int(obs->closeCode()), int(ObsWs::CloseCode::SessionInvalidated));
        QTRY_COMPARE(api->clients()->count(), 1);
        QCOMPARE(api->obsWebSocket()->status(), QStringLiteral("Ligado"));
        QCOMPARE(api->webSocketStatus(), QStringLiteral("Ligado · 1 conectado"));
    }

    void obsAcceptsADeviceTokenAndRevokingDropsIt()
    {
        enableObs();
        const QString secret = api->tokens()->create(QStringLiteral("Companion"));
        QWebSocket *obs = connectObs(secret);
        QTRY_COMPARE(api->clients()->count(), 1);
        QCOMPARE(api->clients()->index(0).data(ApiClientModel::TokenNameRole).toString(), QStringLiteral("Companion"));
        QSignalSpy gone(obs, &QWebSocket::disconnected);
        QVERIFY(api->tokens()->revoke(api->tokens()->tokens().first().id));
        QVERIFY(gone.wait());
        QTRY_COMPARE(api->clients()->count(), 0);
    }

    void newMainTokenDropsObsClients()
    {
        enableObs();
        QWebSocket *obs = connectObs(api->token());
        QTRY_COMPARE(api->clients()->count(), 1);
        QSignalSpy gone(obs, &QWebSocket::disconnected);
        api->regenerateToken();
        QVERIFY(gone.wait());
        QTRY_COMPARE(api->clients()->count(), 0);
    }

    void restoreDefaultsTurnsObsWebSocketOff()
    {
        enableObs();
        QVERIFY(api->obsWebSocket()->running());
        api->restoreDefaults();
        QVERIFY(!api->obsWebSocket()->enabled());
        QVERIFY(!api->obsWebSocket()->running());
        QCOMPARE(api->obsWebSocket()->port(), ApiSettings::DefaultObsWebSocketPort);
        QCOMPARE(rig->settings->value(QStringLiteral("api/obsWebSocketEnabled")).toBool(), false);
    }

    void retranslateCoversTheObsChannel()
    {
        enableObs();
        QSignalSpy status(api->obsWebSocket(), &ApiChannel::statusChanged);
        api->retranslate();
        QVERIFY(status.isEmpty()); // nada mudou: nada avisa
        PrefixTranslator english;
        QCoreApplication::installTranslator(&english);
        api->retranslate();
        QCoreApplication::removeTranslator(&english);
        QCOMPARE(status.size(), 1);
        QVERIFY(api->obsWebSocket()->status().startsWith(QStringLiteral("EN ")));
        api->retranslate();
        QCOMPARE(api->obsWebSocket()->status(), QStringLiteral("Ligado"));
    }
};

QTEST_MAIN(TestApiObsWebSocketChannel)
#include "tst_apiobswebsocketchannel.moc"
