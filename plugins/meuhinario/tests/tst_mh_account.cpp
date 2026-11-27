#include "FakeHost.h"

#include "AccountService.h"
#include "ApiSamples.h"
#include "FakeTransport.h"
#include "HymnBrowser.h"
#include "HymnSource.h"
#include "LibraryStore.h"
#include "MeuHinarioClient.h"
#include "MeuHinarioPlugin.h"
#include "PresentationHub.h"
#include "SyncSchedule.h"

#include <QJsonObject>
#include <QSignalSpy>
#include <QTest>
#include <QUrl>

#include <memory>

using namespace fourclip::meuhinario;
using fourclip::plugincommon::FakeTransport;
using fourclip::plugincommon::test::FakeHost;

namespace {

const QString TokenKey = QStringLiteral("token");
const QString OldToken = QStringLiteral("token-antigo");
const QString Revoke = QStringLiteral("DELETE /api/v1/tokens/current");
const QString Settings = QStringLiteral("GET /api/v1/presentation-settings");
const QString Hymnals = QStringLiteral("GET /api/v1/hymnals");
const QString DeviceCodes = QStringLiteral("POST /api/v1/device-codes");
const QUrl AuthorizationPage(QStringLiteral("https://meuhinario.com.br/dispositivo?code=WXYZ-BCDF"));
constexpr int HttpCreated = 201;
constexpr int HttpOk = 200;
constexpr int HttpNoContent = 204;
constexpr int HttpUnauthorized = 401;
constexpr int SettleMs = 50;
constexpr int CastleId = 15;

QJsonObject deviceCodeJson()
{
    return {{QStringLiteral("device_code"), QStringLiteral("dc-1")},
        {QStringLiteral("user_code"), QStringLiteral("WXYZ-BCDF")},
        {QStringLiteral("verification_uri"), QStringLiteral("https://meuhinario.com.br/dispositivo")},
        {QStringLiteral("verification_uri_complete"), AuthorizationPage.toString()},
        {QStringLiteral("expires_in"), 600}, {QStringLiteral("interval"), 5}};
}

Hymn castleHymn()
{
    Hymn hymn;
    hymn.id = CastleId;
    hymn.number = CastleId;
    hymn.name = QStringLiteral("Castelo forte");
    hymn.hymnalId = 1;
    hymn.lyric = QStringLiteral("a1\na2\n\nb1\nb2");
    return hymn;
}

} // namespace

// Saída da conta: revoga o token no servidor, esquece tudo aqui e avisa quando o servidor não
// respondeu (o acesso deste computador pode continuar valendo na conta).
class TestAccount : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        m_host = std::make_unique<FakeHost>();
        m_host->writeSecret(TokenKey, OldToken);
        m_store = std::make_unique<LibraryStore>(m_host->storagePath() + QStringLiteral("/library"));
        m_store->saveAccount({7, QStringLiteral("Ana"), QStringLiteral("ana@example.com")});
        m_transport = std::make_unique<FakeTransport>();
        m_client = std::make_unique<MeuHinarioClient>(m_transport.get());
        m_account = std::make_unique<AccountService>(m_host.get(), m_client.get(), m_store.get());
        m_opened.clear();
        m_account->setUrlOpener([this](const QUrl &url) {
            m_opened.append(url);
            return true;
        });
        QVERIFY(m_account->signedIn());
    }

    void cleanup()
    {
        m_account.reset();
        m_client.reset();
        m_transport.reset();
        m_store.reset();
        m_host.reset();
    }

    // Entrar abre o navegador sozinho, já na página de autorização com o código preenchido, assim
    // que o código chega (antes dele não há o que abrir).
    void loginOpensTheAuthorizationPageWithTheCode()
    {
        m_transport->replyJson(DeviceCodes, HttpCreated, deviceCodeJson());
        m_account->startLogin();
        QVERIFY(m_opened.isEmpty());

        QTRY_COMPARE(m_opened.size(), 1);
        QCOMPARE(m_opened.constFirst(), AuthorizationPage);

        // "Abrir de novo" volta à mesma página; cancelar não abre nada.
        m_account->openVerificationPage();
        m_account->cancelLogin();
        QCOMPARE(m_opened, (QList<QUrl>{AuthorizationPage, AuthorizationPage}));
    }

    void loginCancelledBeforeTheCodeOpensNothing()
    {
        m_transport->replyJson(DeviceCodes, HttpCreated, deviceCodeJson());
        m_account->startLogin();
        m_account->cancelLogin();

        QTest::qWait(SettleMs);
        QVERIFY(m_opened.isEmpty());
    }

    // Os seletores só oferecem configurações que ainda estão na conta.
    void settingsHideTheRemovedOnes()
    {
        PresentationSetting first, second;
        first.id = 1;
        first.name = QStringLiteral("Telão");
        second.id = 2;
        second.name = QStringLiteral("Câmera");
        m_store->saveSettings({first, second});
        m_store->saveSettings({second}); // a 1 sumiu da conta

        const QVariantList settings = m_account->settings();
        QCOMPARE(settings.size(), 1);
        QCOMPARE(settings.constFirst().toMap().value(QStringLiteral("id")).toInt(), 2);
    }

    // Dois hinários com o mesmo nome se distinguem pela descrição (o "title" do Meu Hinário).
    void hymnalsCarryTheirDescription()
    {
        Hymnal church, children, plain;
        church.id = 1;
        church.name = QStringLiteral("Corinhos");
        church.title = QStringLiteral("Tabernáculo da fé");
        children.id = 2;
        children.name = QStringLiteral("Corinhos");
        children.title = QStringLiteral("  Para crianças ");
        plain.id = 3;
        plain.name = QStringLiteral("Harpa Cristã");
        m_store->saveHymnals({church, children, plain});

        QStringList descriptions;
        for (const QVariant &hymnal : m_account->hymnals())
            descriptions.append(hymnal.toMap().value(QStringLiteral("description")).toString());
        QCOMPARE(descriptions, (QStringList{QStringLiteral("Tabernáculo da fé"), QStringLiteral("Para crianças"), QString()}));
    }

    // Nos resultados da busca, a linha do hinário leva a descrição dele.
    void searchResultsCarryTheHymnalDescription()
    {
        Hymnal church;
        church.id = 1;
        church.name = QStringLiteral("Corinhos");
        church.title = QStringLiteral("Tabernáculo da fé");
        m_store->saveHymnals({church});
        Hymn hymn = castleHymn();
        hymn.hymnalName = church.name;
        QVERIFY(m_store->upsertHymn(hymn));

        HymnSource source(m_client.get(), m_store.get());
        HymnBrowser browser(&source, m_client.get(), m_store.get());
        const QVariantMap result = browser.results().value(0).toMap();
        QCOMPARE(result.value(QStringLiteral("hymnalName")).toString(), QStringLiteral("Corinhos"));
        QCOMPARE(result.value(QStringLiteral("hymnalDescription")).toString(), QStringLiteral("Tabernáculo da fé"));
    }

    void logoutRevokesWithTheOldToken()
    {
        m_transport->reply(Revoke, HttpNoContent, {});
        m_account->logout();

        QCOMPARE(m_transport->routes(), QStringList{Revoke});
        QCOMPARE(m_transport->requests.first().bearerToken, OldToken);
        QVERIFY(!m_account->signedIn());
        QVERIFY(!m_host->secrets.contains(TokenKey));
        QVERIFY(!m_store->account());

        QTest::qWait(SettleMs);
        QVERIFY(m_account->notice().isEmpty());
    }

    void logoutWithoutNetworkForgetsAndWarns()
    {
        m_transport->replyOffline(Revoke);
        QSignalSpy changed(m_account.get(), &AccountService::accountChanged);
        m_account->logout();

        QVERIFY(!m_account->signedIn());
        QVERIFY(!m_host->secrets.contains(TokenKey));
        QVERIFY(!m_store->account());
        QVERIFY(m_account->notice().isEmpty()); // só depois da resposta

        QVERIFY(QTest::qWaitFor([this] { return !m_account->notice().isEmpty(); }, 2000));
        QVERIFY(changed.size() >= 2); // saiu + aviso
    }

    void logoutAfterExpiredTokenDoesNotWarn()
    {
        m_transport->replyJson(Revoke, HttpUnauthorized, {});
        m_account->logout();

        QTest::qWait(SettleMs);
        QCOMPARE(m_transport->pendingReplies(), 0);
        QVERIFY(!m_account->signedIn());
        QVERIFY(m_account->notice().isEmpty());
    }

    // Sem o cancel da sincronização, a resposta em voo regravaria o cache depois de sair.
    void logoutDuringSyncLeavesCacheEmpty()
    {
        m_transport->replyJson(Settings, HttpOk, samples::dataList({samples::settingJson(3, false)}));
        m_transport->replyJson(Hymnals, HttpOk, samples::dataList({samples::hymnalJson(2, QStringLiteral("Harpa"))}));
        m_transport->reply(Revoke, HttpNoContent, {});
        m_account->sync();
        QVERIFY(m_account->syncing());

        m_account->logout();
        QVERIFY(!m_account->syncing());

        QTest::qWait(SettleMs);
        QVERIFY(!m_account->syncing());
        QVERIFY(m_store->settings().isEmpty());
        QVERIFY(m_store->hymnals().isEmpty());
        QVERIFY(!m_store->account());
        QVERIFY(!m_transport->routes().contains(Hymnals));
    }

    // 401 na sincronização (a automática, no meio do evento, ou o acesso desconectado na conta):
    // sai da conta, mas hinos, configurações e conta guardados ficam (nada muda no ar).
    void expiredSessionKeepsTheCache()
    {
        PresentationSetting setting;
        setting.id = 3;
        setting.name = QStringLiteral("Telão");
        m_store->saveSettings({setting});
        m_transport->replyJson(Settings, HttpUnauthorized, {});
        QSignalSpy changed(m_account.get(), &AccountService::accountChanged);

        m_account->sync();
        QTRY_VERIFY_WITH_TIMEOUT(!m_account->signedIn(), ScheduleTimeoutMs);
        QVERIFY(!m_host->secrets.contains(TokenKey));
        QCOMPARE(m_store->settings().size(), 1);
        QVERIFY(m_store->account());
        QVERIFY(!m_account->notice().isEmpty());
        QVERIFY(!m_account->syncing());
        QCOMPARE(changed.size(), 1); // o 401 do client e o da sincronização: um aviso só
    }

    // A5: a sincronização automática chama o tick a cada intervalo (aqui 20 ms, no app 15 min).
    void scheduleTicksEveryInterval()
    {
        int ticks = 0;
        SyncSchedule schedule(std::chrono::milliseconds(ScheduleTestMs), [&ticks] { ++ticks; });
        QCOMPARE(ticks, 0); // nunca na hora de criar: o activate já sincroniza
        QTRY_VERIFY_WITH_TIMEOUT(ticks >= 3, ScheduleTimeoutMs);
    }

    // O plugin liga o relógio: com a conta ativa, cada tique tenta sincronizar (aqui sem servidor:
    // 127.0.0.1:1 recusa na hora) e o hino no ar continua com a letra.
    void pluginSyncsOnItsSchedule()
    {
        qputenv("FOURCLIP_MEUHINARIO_URL", "http://127.0.0.1:1");
        FakeHost host;
        host.writeSecret(TokenKey, OldToken);
        LibraryStore(host.storagePath() + QStringLiteral("/library")).upsertHymn(castleHymn());
        host.addInput(1, {{QStringLiteral("setting"), 0}});
        MeuHinarioPlugin plugin{std::chrono::milliseconds(ScheduleTestMs)};
        plugin.activate(host);
        plugin.inputsChanged();
        auto *account = qobject_cast<AccountService *>(host.controller->property("account").value<QObject *>());
        auto *hub = qobject_cast<PresentationHub *>(host.controller->property("hub").value<QObject *>());
        QVERIFY(account && hub);
        hub->presentHymnIn(hub->presentationOf(1), CastleId);

        int rounds = 0;
        connect(account, &AccountService::syncChanged, this, [&rounds, account] { rounds += account->syncing() ? 1 : 0; });
        QTRY_VERIFY_WITH_TIMEOUT(rounds >= 3, ScheduleTimeoutMs);
        QVERIFY(account->signedIn());
        const QVariantMap view = hub->inputView(1);
        QCOMPARE(view.value(QStringLiteral("hymn")).toMap().value(QStringLiteral("id")).toInt(), CastleId);
        QVERIFY(view.value(QStringLiteral("visible")).toBool());
        plugin.deactivate();
    }

private:
    static constexpr int ScheduleTestMs = 20;
#ifdef Q_OS_WIN
    // No Windows o 127.0.0.1:1 só recusa depois das novas tentativas do TCP (~2 s por rodada).
    static constexpr int ScheduleTimeoutMs = 15000;
#else
    static constexpr int ScheduleTimeoutMs = 5000;
#endif

    std::unique_ptr<FakeHost> m_host;
    std::unique_ptr<LibraryStore> m_store;
    std::unique_ptr<FakeTransport> m_transport;
    std::unique_ptr<MeuHinarioClient> m_client;
    std::unique_ptr<AccountService> m_account;
    QList<QUrl> m_opened;
};

QTEST_MAIN(TestAccount)
#include "tst_mh_account.moc"
