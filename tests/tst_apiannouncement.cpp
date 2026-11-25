#include "ApiAnnouncement.h"
#include "ApiController.h"
#include "ApiPairing.h"
#include "ApiState.h"
#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MediaController.h"
#include "MemorySecretStore.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "RecordingController.h"
#include "StreamingController.h"
#include "SwitcherController.h"
#include "TransitionsController.h"

#include <QHostAddress>
#include <QJsonObject>
#include <QSettings>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QUrlQuery>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

// O que o anunciador falso recebeu (fica com o teste: o anunciador é do ApiController).
struct AnnouncerLog
{
    QList<ServiceAnnouncement> announced;
    int withdrawals = 0;
    int refusals = 0; // quantos announce() seguintes o "sistema" recusa
    bool confirms = true; // false: aceita e nunca confirma (macOS com a Rede local negada)
    bool announcing = false;
};

class FakeAnnouncer final : public ServiceAnnouncer
{
public:
    explicit FakeAnnouncer(AnnouncerLog *log)
        : m_log(log)
    {
    }
    bool announce(const ServiceAnnouncement &announcement) override
    {
        if (m_log->refusals > 0) {
            --m_log->refusals;
            return false;
        }
        m_log->announced.append(announcement);
        m_log->announcing = true;
        if (m_log->confirms)
            notifyConfirmed();
        return true;
    }
    void withdraw() override
    {
        ++m_log->withdrawals;
        m_log->announcing = false;
    }
    bool announcing() const override { return m_log->announcing; }
    // O registro caiu depois de aceito (o mDNSResponder reiniciou).
    void drop()
    {
        m_log->announcing = false;
        notifyLost();
    }
    // O sistema confirmou o registro (atrasado).
    void confirm() { notifyConfirmed(); }

private:
    AnnouncerLog *m_log;
};

QByteArray txtValue(const ServiceAnnouncement &announcement, const QByteArray &key)
{
    for (const auto &[name, value] : announcement.txt) {
        if (name == key)
            return value;
    }
    return {};
}

} // namespace

// Anúncio mDNS (_fourclip._tcp) e o endereço que o app recebe: QR do pareamento, hello e state.
class TestApiAnnouncement : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    MediaController *media = nullptr;
    QSettings *settings = nullptr;
    ApiController *api = nullptr;
    AnnouncerLog log;
    int settingsCount = 0;

    static int freePort()
    {
        QTcpServer probe;
        probe.listen(QHostAddress::Any, 0);
        return probe.serverPort();
    }

private slots:
    void init()
    {
        log = {};
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        output = new OutputController(engine, streaming, recording, this);
        media = new MediaController(engine, inputs, this);
        settings = new QSettings(dir.filePath(QStringLiteral("a%1.ini").arg(++settingsCount)), QSettings::IniFormat, this);
        ApiController::Parts parts{settings, &secrets, {inputs, switcher, overlays, output, media}};
        parts.announcer = std::make_unique<FakeAnnouncer>(&log);
        parts.computerName = QStringLiteral("MacBook da mídia");
        parts.fourclipVersion = QStringLiteral("1.2.3");
        api = new ApiController(std::move(parts), this);
    }

    void cleanup()
    {
        delete api;
        for (QObject *each : std::initializer_list<QObject *>{settings, media, output, recording, streaming, overlays,
                                                              switcher, inputs, engine})
            delete each;
    }

    void nothingIsAnnouncedWithTheWebSocketOff()
    {
        QVERIFY(log.announced.isEmpty());
        QVERIFY(!log.announcing);
    }

    void webSocketOnAnnouncesFourclipWithTxt()
    {
        const int port = freePort();
        api->setWebSocketPort(port);
        api->setWebSocketEnabled(true);
        QVERIFY(api->webSocketRunning());
        QCOMPARE(log.announced.size(), 1);
        const ServiceAnnouncement &announced = log.announced.constLast();
        QCOMPARE(announced.type, QStringLiteral("_fourclip._tcp"));
        QCOMPARE(announced.name, QStringLiteral("MacBook da mídia"));
        QCOMPARE(announced.port, port);
        QCOMPARE(txtValue(announced, "name"), QStringLiteral("MacBook da mídia").toUtf8());
        QCOMPARE(txtValue(announced, "protocol"), QByteArray("1"));
        QCOMPARE(txtValue(announced, "version"), QByteArray("1.2.3"));
        QVERIFY(txtValue(announced, "http").isEmpty()); // HTTP desligado
    }

    void httpAndPortChangesAnnounceAgainAndOffWithdraws()
    {
        api->setWebSocketPort(freePort());
        api->setWebSocketEnabled(true);
        const int httpPort = freePort();
        api->setHttpPort(httpPort);
        api->setHttpEnabled(true);
        QCOMPARE(log.announced.size(), 2);
        QCOMPARE(txtValue(log.announced.constLast(), "http"), QByteArray::number(httpPort));

        const int newPort = freePort();
        api->setWebSocketPort(newPort);
        QCOMPARE(log.announced.size(), 3);
        QCOMPARE(log.announced.constLast().port, newPort);

        api->refreshAddress(); // nada mudou: não anuncia de novo
        QCOMPARE(log.announced.size(), 3);

        api->setWebSocketEnabled(false);
        QVERIFY(!log.announcing);
        QCOMPARE(log.announced.size(), 3);
    }

    void portInUseIsNotAnnounced()
    {
        QTcpServer busy;
        QVERIFY(busy.listen(QHostAddress::Any, 0));
        api->setWebSocketPort(busy.serverPort());
        api->setWebSocketEnabled(true);
        QVERIFY(!api->webSocketRunning());
        QVERIFY(log.announced.isEmpty());
        QVERIFY(api->state()->identity().value(QStringLiteral("wsPort")).isNull());
    }

    void closingTheFourclipLeavesTheNetwork()
    {
        api->setWebSocketPort(freePort());
        api->setWebSocketEnabled(true);
        QVERIFY(log.announcing);
        delete api;
        api = nullptr;
        QVERIFY(!log.announcing);
        QCOMPARE(log.withdrawals, 1);
    }

    // O QR do pareamento leva o endereço de verdade: IP, porta do WebSocket, código e o HTTP só
    // quando ligado; sem WebSocket ou sem código, nada.
    void pairingLinkFollowsTheServers()
    {
        ApiPairing *pairing = api->pairing();
        pairing->generate();
        QVERIFY(pairing->link().isEmpty()); // WebSocket desligado
        const int wsPort = freePort();
        api->setWebSocketPort(wsPort);
        api->setWebSocketEnabled(true);
        if (QHostAddress(api->address()).isLoopback())
            QSKIP("Computador sem rede: o link do QR fica vazio de propósito.");
        const QUrl link(pairing->link());
        QCOMPARE(link.scheme(), QStringLiteral("fourclip"));
        QCOMPARE(link.host(), QStringLiteral("pair"));
        const QUrlQuery query(link);
        QCOMPARE(query.queryItemValue(QStringLiteral("host")), api->address());
        QCOMPARE(query.queryItemValue(QStringLiteral("port")), QString::number(wsPort));
        QCOMPARE(query.queryItemValue(QStringLiteral("code")), pairing->digits());
        QCOMPARE(query.queryItemValue(QStringLiteral("name"), QUrl::FullyDecoded), QStringLiteral("MacBook da mídia"));
        QVERIFY(!query.hasQueryItem(QStringLiteral("http")));

        const int httpPort = freePort();
        api->setHttpPort(httpPort);
        api->setHttpEnabled(true);
        QCOMPARE(QUrlQuery(QUrl(pairing->link())).queryItemValue(QStringLiteral("http")), QString::number(httpPort));

        api->setWebSocketEnabled(false);
        QVERIFY(pairing->link().isEmpty());
    }

    void stateAndHelloCarryTheEndpoint()
    {
        QJsonObject identity = api->state()->identity();
        QCOMPARE(identity.value(QStringLiteral("host")).toString(), QStringLiteral("MacBook da mídia"));
        QVERIFY(identity.value(QStringLiteral("wsPort")).isNull());
        QVERIFY(identity.value(QStringLiteral("httpPort")).isNull());
        const int wsPort = freePort();
        api->setWebSocketPort(wsPort);
        api->setWebSocketEnabled(true);
        const int httpPort = freePort();
        api->setHttpPort(httpPort);
        api->setHttpEnabled(true);
        identity = api->state()->identity();
        QCOMPARE(identity.value(QStringLiteral("wsPort")).toInt(), wsPort);
        QCOMPARE(identity.value(QStringLiteral("httpPort")).toInt(), httpPort);
        QCOMPARE(api->state()->state().value(QStringLiteral("httpPort")).toInt(), httpPort);
    }

    void announcementIsBuiltFromTheEndpoint()
    {
        AnnouncerLog own;
        ApiAnnouncement announcement(std::make_unique<FakeAnnouncer>(&own), QStringLiteral("2.0"));
        QVERIFY(!announcement.announcementFor({QStringLiteral("10.0.0.2"), 0, 4601, QStringLiteral("4clip")}));
        const std::optional<ServiceAnnouncement> unnamed = announcement.announcementFor({QStringLiteral("10.0.0.2"), 4600, 0, {}});
        QVERIFY(unnamed);
        QCOMPARE(unnamed->name, QStringLiteral("4clip"));
        announcement.update({QStringLiteral("10.0.0.2"), 4600, 0, QStringLiteral("Sala")});
        announcement.update({QStringLiteral("10.0.0.3"), 4600, 0, QStringLiteral("Sala")}); // o IP não vai no anúncio
        QCOMPARE(own.announced.size(), 1);
    }

    // Recusa na hora: não finge que anunciou; tenta de novo depois de RetryMs.
    void refusedAnnouncementIsRetried()
    {
        AnnouncerLog own;
        own.refusals = 1;
        ApiAnnouncement announcement(std::make_unique<FakeAnnouncer>(&own), QStringLiteral("2.0"));
        const ApiEndpoint endpoint{QStringLiteral("10.0.0.2"), 4600, 0, QStringLiteral("Sala")};
        announcement.update(endpoint);
        QVERIFY(own.announced.isEmpty());
        QVERIFY(announcement.retrying());
        announcement.update(endpoint); // o mesmo endpoint também tenta (antes saía cedo)
        QCOMPARE(own.announced.size(), 1);
        QVERIFY(!announcement.retrying());
    }

    void lostAnnouncementComesBack()
    {
        AnnouncerLog own;
        auto announcer = std::make_unique<FakeAnnouncer>(&own);
        FakeAnnouncer *fake = announcer.get();
        ApiAnnouncement announcement(std::move(announcer), QStringLiteral("2.0"));
        announcement.update({QStringLiteral("10.0.0.2"), 4600, 0, QStringLiteral("Sala")});
        fake->drop();
        QVERIFY(announcement.retrying());
        QTRY_COMPARE_WITH_TIMEOUT(own.announced.size(), 2, ApiAnnouncement::RetryMs * 2);
        QVERIFY(own.announcing);
    }

    // macOS com a permissão Rede local negada: o registro é aceito e o sistema nunca responde.
    // Depois de ConfirmTimeoutMs a tela de API precisa saber, para avisar o operador.
    void unconfirmedAnnouncementIsReported()
    {
        log.confirms = false;
        QSignalSpy changed(api, &ApiController::announcementChanged);
        api->setWebSocketPort(freePort());
        api->setWebSocketEnabled(true);
        QCOMPARE(log.announced.size(), 1);
        QVERIFY(!api->announcementUnconfirmed()); // ainda dentro do prazo
        QTRY_VERIFY_WITH_TIMEOUT(api->announcementUnconfirmed(), ApiAnnouncement::ConfirmTimeoutMs * 2);
        QCOMPARE(changed.count(), 1);

        api->setWebSocketEnabled(false); // sem anúncio, nada a avisar
        QVERIFY(!api->announcementUnconfirmed());
        QCOMPARE(changed.count(), 2);
    }

    // A permissão foi dada depois (ou o operador demorou a responder): a confirmação limpa o aviso.
    void lateConfirmationClearsTheWarning()
    {
        AnnouncerLog own;
        own.confirms = false;
        auto announcer = std::make_unique<FakeAnnouncer>(&own);
        FakeAnnouncer *fake = announcer.get();
        int changes = 0;
        ApiAnnouncement announcement(std::move(announcer), QStringLiteral("2.0"), [&changes] { ++changes; });
        announcement.update({QStringLiteral("10.0.0.2"), 4600, 0, QStringLiteral("Sala")});
        QTRY_VERIFY_WITH_TIMEOUT(announcement.unconfirmed(), ApiAnnouncement::ConfirmTimeoutMs * 2);
        fake->confirm();
        QVERIFY(!announcement.unconfirmed());
        QCOMPARE(changes, 2);
    }

    void confirmedAnnouncementNeverWarns()
    {
        AnnouncerLog own;
        ApiAnnouncement announcement(std::make_unique<FakeAnnouncer>(&own), QStringLiteral("2.0"));
        ApiAnnouncement nothing(std::make_unique<NullServiceAnnouncer>(), QStringLiteral("2.0")); // sem mDNS
        announcement.update({QStringLiteral("10.0.0.2"), 4600, 0, QStringLiteral("Sala")});
        nothing.update({QStringLiteral("10.0.0.2"), 4600, 0, QStringLiteral("Sala")});
        QTest::qWait(ApiAnnouncement::ConfirmTimeoutMs + 500);
        QVERIFY(!announcement.unconfirmed());
        QVERIFY(!nothing.unconfirmed());
    }

    // O DNS-SD aceita até 63 bytes no nome da instância; acentos ocupam 2.
    void longNamesAreCutWithoutBreakingCharacters()
    {
        AnnouncerLog own;
        ApiAnnouncement announcement(std::make_unique<FakeAnnouncer>(&own), QStringLiteral("2.0"));
        const QString name = QStringLiteral("MacBook Pro da equipe de mídia da Igreja — Sala de comunicação 2 ")
                                 .repeated(5);
        const std::optional<ServiceAnnouncement> built = announcement.announcementFor({{}, 4600, 0, name});
        QVERIFY(built);
        const QByteArray instance = built->name.toUtf8();
        QVERIFY(instance.size() <= ApiAnnouncement::MaxInstanceNameBytes);
        QCOMPARE(instance.size(), ApiAnnouncement::MaxInstanceNameBytes - 1); // o "ç" não cabia inteiro
        QVERIFY(name.startsWith(built->name));
        const QByteArray txtName = txtValue(*built, "name");
        QVERIFY(txtName.size() <= ApiAnnouncement::MaxTxtNameBytes);
        QVERIFY(name.startsWith(QString::fromUtf8(txtName)));
        QVERIFY(built->txtRecord().size() < 512);
    }

    void txtRecordIsLengthPrefixed()
    {
        ServiceAnnouncement announcement;
        QCOMPARE(announcement.txtRecord(), QByteArray(1, '\0'));
        announcement.txt = {{"name", "Sala"}, {"protocol", "1"}};
        QCOMPARE(announcement.txtRecord(), QByteArray("\x09name=Sala\x0aprotocol=1"));
    }
};

QTEST_MAIN(TestApiAnnouncement)
#include "tst_apiannouncement.moc"
