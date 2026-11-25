#include "ApiClientModel.h"
#include "ApiController.h"
#include "ApiPairing.h"
#include "ApiProtocol.h"
#include "ApiTokenModel.h"
#include "ApiTokenRegistry.h"
#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MediaController.h"
#include "MemorySecretStore.h"
#include "SecretStore.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "RecordingController.h"
#include "StreamingController.h"
#include "SwitcherController.h"

#include <QJsonDocument>
#include <QSettings>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTest>
#include <QWebSocket>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

// Cofre que existe mas não deixa ler (Keychain bloqueado, acesso negado), e conta as escritas.
class LockedSecretStore final : public SecretStore
{
public:
    QString read(const QString &) const override { return {}; }
    Lookup lookup(const QString &) const override { return {Lookup::Status::Failed, {}}; }
    bool write(const QString &, const QString &) override
    {
        ++writes;
        return true;
    }
    void remove(const QString &) override {}

    int writes = 0;
};

} // namespace

// App.api: configurações no QSettings, portas validadas, status, token e clientes.
class TestApiController : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    MemorySecretStore *secrets = nullptr;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    MediaController *media = nullptr;
    QSettings *settings = nullptr;
    ApiController *api = nullptr;
    int settingsCount = 0;

    ApiController *makeController()
    {
        return new ApiController({settings, secrets, {inputs, switcher, overlays, output, media}}, this);
    }

    // Uma porta livre agora (o sistema escolhe e a soltamos).
    static int freePort()
    {
        QTcpServer probe;
        probe.listen(QHostAddress::Any, 0);
        return probe.serverPort();
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        secrets = new MemorySecretStore;
        streaming = new StreamingController(secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        output = new OutputController(engine, streaming, recording, this);
        media = new MediaController(engine, inputs, this);
        settings = new QSettings(dir.filePath(QStringLiteral("s%1.ini").arg(++settingsCount)), QSettings::IniFormat, this);
        api = makeController();
    }

    void cleanup()
    {
        delete api;
        delete settings;
        delete media;
        delete output;
        delete recording;
        delete streaming;
        delete secrets;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
    }

    void startsOffWithDefaultPorts()
    {
        QVERIFY(!api->webSocketEnabled());
        QVERIFY(!api->httpEnabled());
        QCOMPARE(api->webSocketPort(), 4600);
        QCOMPARE(api->httpPort(), 4601);
        QVERIFY(!api->webSocketRunning());
        QCOMPARE(api->webSocketStatus(), QStringLiteral("Desligado"));
        QVERIFY(api->maskedToken().isEmpty()); // nenhum servidor ligou ainda
        QVERIFY(api->webSocketAddress().startsWith(QStringLiteral("ws://")));
        QVERIFY(api->webSocketAddress().endsWith(QStringLiteral(":4600")));
        QVERIFY(api->httpAddress().endsWith(QStringLiteral(":4601/api/v1")));
    }

    void settingsRoundTrip()
    {
        ApiSettings custom;
        custom.webSocketEnabled = true;
        custom.webSocketPort = 5000;
        QCOMPARE(ApiSettings::fromMap(custom.toMap()), custom);
        const ApiSettings invalid = ApiSettings::fromMap({{QStringLiteral("httpPort"), 80}});
        QCOMPARE(invalid.httpPort, ApiSettings::DefaultHttpPort);
    }

    void invalidPortsAreIgnored()
    {
        QSignalSpy changed(api, &ApiController::settingsChanged);
        api->setWebSocketPort(80);
        api->setHttpPort(70000);
        api->setWebSocketPort(4600); // igual: não muda
        QVERIFY(changed.isEmpty());
        api->setHttpPort(5001);
        QCOMPARE(changed.size(), 1);
        QCOMPARE(api->httpPort(), 5001);
    }

    void enablingStartsTheServerAndCreatesTheToken()
    {
        api->setWebSocketPort(freePort());
        QSignalSpy token(api, &ApiController::tokenChanged);
        QSignalSpy status(api, &ApiController::webSocketStatusChanged);
        api->setWebSocketEnabled(true);
        QVERIFY(api->webSocketRunning());
        QCOMPARE(api->webSocketStatus(), QStringLiteral("Ligado"));
        QCOMPARE(token.size(), 1);
        QCOMPARE(status.size(), 1);
        QVERIFY(api->maskedToken().startsWith(QStringLiteral("stk_")));
        QVERIFY(api->token().startsWith(api->maskedToken().left(8)));

        api->setWebSocketEnabled(false);
        QVERIFY(!api->webSocketRunning());
        QCOMPARE(api->webSocketStatus(), QStringLiteral("Desligado"));
    }

    void settingsPersistAndServersComeBackOn()
    {
        const int port = freePort();
        api->setHttpPort(port);
        api->setHttpEnabled(true);
        QVERIFY(api->httpRunning());
        delete api;
        api = makeController();
        QVERIFY(api->httpEnabled());
        QCOMPARE(api->httpPort(), port);
        QVERIFY(api->httpRunning());
    }

    void portInUseShowsInTheStatus()
    {
        QTcpServer blocker;
        QVERIFY(blocker.listen(QHostAddress::Any, 0));
        const int port = blocker.serverPort();
        if (port < ApiSettings::MinPort)
            QSKIP("o sistema deu uma porta abaixo de 1024");
        api->setWebSocketPort(port);
        api->setWebSocketEnabled(true);
        QVERIFY(!api->webSocketRunning());
        QCOMPARE(api->webSocketStatus(), QStringLiteral("Porta %1 em uso").arg(port));
    }

    void clientsAppearInTheModelAndCanBeDisconnected()
    {
        const int port = freePort();
        api->setWebSocketPort(port);
        api->setWebSocketEnabled(true);
        QWebSocket client;
        QSignalSpy connected(&client, &QWebSocket::connected);
        client.open(QUrl(QStringLiteral("ws://127.0.0.1:%1").arg(port)));
        QVERIFY(connected.wait());
        const QJsonObject hello{{QStringLiteral("type"), QStringLiteral("hello")},
                                {QStringLiteral("token"), api->token()},
                                {QStringLiteral("client"), QStringLiteral("4clip Remoto")}};
        client.sendTextMessage(QString::fromUtf8(QJsonDocument(hello).toJson()));
        QTRY_COMPARE(api->clients()->count(), 1);
        QCOMPARE(api->webSocketStatus(), QStringLiteral("Ligado · 1 conectado"));
        const QModelIndex row = api->clients()->index(0);
        QCOMPARE(row.data(ApiClientModel::NameRole).toString(), QStringLiteral("4clip Remoto"));
        QCOMPARE(row.data(ApiClientModel::AddressRole).toString(), QStringLiteral("127.0.0.1"));

        api->disconnectClient(row.data(ApiClientModel::ClientIdRole).toInt());
        QTRY_COMPARE(api->clients()->count(), 0);
        QCOMPARE(api->webSocketStatus(), QStringLiteral("Ligado"));
    }

    void regenerateTokenChangesItAndDropsClients()
    {
        const int port = freePort();
        api->setWebSocketPort(port);
        api->setWebSocketEnabled(true);
        const QString before = api->token();
        QWebSocket client;
        QSignalSpy connected(&client, &QWebSocket::connected);
        client.open(QUrl(QStringLiteral("ws://127.0.0.1:%1").arg(port)));
        QVERIFY(connected.wait());
        client.sendTextMessage(QStringLiteral(R"({"type":"hello","token":"%1"})").arg(before));
        QTRY_COMPARE(api->clients()->count(), 1);

        QSignalSpy token(api, &ApiController::tokenChanged);
        api->regenerateToken();
        QCOMPARE(token.size(), 1);
        QVERIFY(api->token() != before);
        QTRY_COMPARE(api->clients()->count(), 0);
    }

    void restoreDefaultsTurnsEverythingOff()
    {
        api->setHttpPort(freePort());
        api->setHttpEnabled(true);
        api->restoreDefaults();
        QVERIFY(!api->httpEnabled());
        QVERIFY(!api->httpRunning());
        QCOMPARE(api->httpPort(), ApiSettings::DefaultHttpPort);
        QCOMPARE(settings->value(QStringLiteral("api/httpEnabled")).toBool(), false);
    }

    // Bug: a leitura falhava, o ApiController gerava outro token e sobrescrevia o salvo, e
    // todos os aparelhos configurados perdiam o acesso sem aviso.
    void unreadableVaultNeverOverwritesTheSavedToken()
    {
        settings->setValue(QStringLiteral("api/webSocketEnabled"), true);
        settings->setValue(QStringLiteral("api/webSocketPort"), freePort());
        LockedSecretStore locked;
        ApiController controller({settings, &locked, {inputs, switcher, overlays, output, media}});
        QCOMPARE(locked.writes, 0);
        QVERIFY(!controller.webSocketRunning());
        QCOMPARE(controller.webSocketStatus(), QStringLiteral("Sem acesso ao token no cofre do sistema"));
        QVERIFY(controller.maskedToken().isEmpty());

        // "Gerar novo" é o operador escolhendo trocar: grava e o servidor liga.
        controller.regenerateToken();
        QCOMPARE(locked.writes, 1);
        QVERIFY(controller.webSocketRunning());
    }

    // Bug: Mostrar/Copiar criava um token com os servidores desligados.
    void readingTheTokenDoesNotCreateIt()
    {
        QVERIFY(api->token().isEmpty());
        QVERIFY(api->maskedToken().isEmpty());
        QVERIFY(secrets->read(QStringLiteral("api/token")).isEmpty());
    }

    void bothServersCannotShareAPort()
    {
        QSignalSpy changed(api, &ApiController::settingsChanged);
        api->setHttpPort(api->webSocketPort());
        api->setWebSocketPort(api->httpPort());
        QVERIFY(changed.isEmpty());
        QCOMPARE(api->webSocketPort(), 4600);
        QCOMPARE(api->httpPort(), 4601);
    }

    // Bug: um servidor parado por porta em uso só voltava desligando e religando.
    void blockedServerRetriesWhenTheOtherChanges()
    {
        auto *blocker = new QTcpServer(this);
        QVERIFY(blocker->listen(QHostAddress::Any, 0));
        const int port = blocker->serverPort();
        if (port < ApiSettings::MinPort)
            QSKIP("o sistema deu uma porta abaixo de 1024");
        api->setHttpPort(port);
        api->setHttpEnabled(true);
        QVERIFY(!api->httpRunning());
        delete blocker; // a porta ficou livre
        api->setWebSocketPort(freePort());
        QVERIFY(api->httpRunning());
        QCOMPARE(api->httpStatus(), QStringLiteral("Ligado"));
    }

    void retranslateWithoutChangeIsSilent()
    {
        QSignalSpy status(api, &ApiController::webSocketStatusChanged);
        api->retranslate();
        QVERIFY(status.isEmpty());
    }

    // Liga o WebSocket numa porta livre e conecta um cliente com este token.
    QWebSocket *connectWith(const QString &secret, const QString &name)
    {
        if (!api->webSocketRunning()) {
            api->setWebSocketPort(freePort());
            api->setWebSocketEnabled(true);
        }
        auto *client = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
        QSignalSpy connected(client, &QWebSocket::connected);
        client->open(QUrl(QStringLiteral("ws://127.0.0.1:%1").arg(api->webSocketPort())));
        if (!connected.wait())
            return client;
        const QJsonObject hello{{QStringLiteral("type"), QStringLiteral("hello")},
                                {QStringLiteral("token"), secret},
                                {QStringLiteral("client"), name}};
        client->sendTextMessage(QString::fromUtf8(QJsonDocument(hello).toJson()));
        return client;
    }

    void revokingATokenDropsItsClients()
    {
        api->setWebSocketPort(freePort());
        api->setWebSocketEnabled(true);
        const QString secret = api->tokens()->create(QStringLiteral("Stream Deck"));
        QWebSocket *client = connectWith(secret, QStringLiteral("Deck XL"));
        QTRY_COMPARE(api->clients()->count(), 1);
        QCOMPARE(api->clients()->index(0).data(ApiClientModel::TokenNameRole).toString(), QStringLiteral("Stream Deck"));

        QSignalSpy disconnected(client, &QWebSocket::disconnected);
        QVERIFY(api->tokens()->revoke(api->tokens()->tokens().first().id));
        QCOMPARE(api->clients()->count(), 0); // sai da lista na hora
        QVERIFY(disconnected.wait());
        QCOMPARE(int(client->closeCode()), ApiProtocol::CloseUnauthorized);
    }

    void renamingATokenShowsInConnectedClients()
    {
        api->setWebSocketPort(freePort());
        api->setWebSocketEnabled(true);
        const QString secret = api->tokens()->create(QStringLiteral("Celular"));
        connectWith(secret, QStringLiteral("iPhone"));
        QTRY_COMPARE(api->clients()->count(), 1);
        QSignalSpy changed(api->clients(), &QAbstractItemModel::dataChanged);
        QVERIFY(api->tokens()->rename(api->tokens()->tokens().first().id, QStringLiteral("iPhone do louvor")));
        QCOMPARE(changed.size(), 1);
        QCOMPARE(api->clients()->index(0).data(ApiClientModel::TokenNameRole).toString(), QStringLiteral("iPhone do louvor"));
    }

    // Trocar o token principal derruba só quem usava o principal.
    void newMainTokenKeepsExtraTokenClients()
    {
        api->setWebSocketPort(freePort());
        api->setWebSocketEnabled(true);
        const QString secret = api->tokens()->create(QStringLiteral("Meu Hinário"));
        QWebSocket *extra = connectWith(secret, QStringLiteral("Hinário"));
        QWebSocket *main = connectWith(api->token(), QStringLiteral("Principal"));
        QTRY_COMPARE(api->clients()->count(), 2);
        QSignalSpy mainGone(main, &QWebSocket::disconnected);
        api->regenerateToken();
        QVERIFY(mainGone.wait());
        QCOMPARE(api->clients()->count(), 1);
        QVERIFY(extra->isValid());
        QCOMPARE(api->clients()->index(0).data(ApiClientModel::NameRole).toString(), QStringLiteral("Hinário"));
    }

    void extraTokensSurviveARestartOfTheController()
    {
        const QString secret = api->tokens()->create(QStringLiteral("Planilha"));
        delete api;
        api = makeController();
        QCOMPARE(api->tokens()->tokens().size(), 1);
        QCOMPARE(api->tokens()->model()->count(), 1);
        QVERIFY(api->tokens()->authenticate(secret));
        QVERIFY(!api->pairing()->active());
    }
};

QTEST_MAIN(TestApiController)
#include "tst_apicontroller.moc"
