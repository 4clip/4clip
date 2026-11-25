#include "ApiJson.h"
#include "ApiSamples.h"
#include "FakeTransport.h"
#include "LibraryStore.h"
#include "LibrarySync.h"
#include "MeuHinarioClient.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip::meuhinario;
using fourclip::plugincommon::FakeTransport;

namespace {

const QString Settings = QStringLiteral("GET /api/v1/presentation-settings");
const QString Image1 = QStringLiteral("GET /api/v1/presentation-settings/1/image");
const QString Hymnals = QStringLiteral("GET /api/v1/hymnals");
const QString Package2 = QStringLiteral("GET /api/v1/hymnals/2/package");

struct Fixture
{
    QTemporaryDir dir;
    FakeTransport transport;
    MeuHinarioClient client{&transport};
    LibraryStore store{dir.path()};
    LibrarySync sync{&client, &store};
    QSignalSpy finished{&sync, &LibrarySync::finished};
    QSignalSpy failed{&sync, &LibrarySync::failed};

    // Hinário 2 marcado offline e um hino avulso (id 50, hinário 1) no cache.
    void prepareCache()
    {
        store.saveHymnals({ApiJson::hymnalFromJson(samples::hymnalJson(2, QStringLiteral("Harpa")))});
        store.setOffline(2, true);
        store.upsertHymn(ApiJson::hymnFromJson(samples::hymnJson(50, 5, 1, QStringLiteral("Antigo"))));
    }

    void replyServer(const QString &settingUpdatedAt, const QString &checksum)
    {
        transport.replyJson(Settings, 200,
            samples::dataList({samples::settingJson(1, true, settingUpdatedAt), samples::settingJson(3, false)}));
        transport.reply(Image1, 200, samples::pngBytes(), "image/png");
        transport.replyJson(Hymnals, 200,
            samples::dataList({samples::hymnalJson(1, QStringLiteral("Cantor Cristão")), samples::hymnalJson(2, QStringLiteral("Harpa"))}));
        transport.replyJson(Package2, 200,
            samples::packageJson(2, {samples::hymnJson(20, 1, 2, QStringLiteral("A")), samples::hymnJson(21, 2, 2, QStringLiteral("B"))}, checksum));
        transport.replyJson(QStringLiteral("GET /api/v1/hymns/50"), 200,
            {{QStringLiteral("data"), samples::hymnJson(50, 5, 1, QStringLiteral("Atualizado"))}});
    }

    bool waitDone()
    {
        return QTest::qWaitFor([this] { return !finished.isEmpty() || !failed.isEmpty(); }, 2000);
    }
};

} // namespace

class TestLibrarySync : public QObject
{
    Q_OBJECT

private slots:
    void firstSyncFillsTheCache()
    {
        Fixture f;
        f.prepareCache();
        f.replyServer(QStringLiteral("2026-02-01T08:00:00Z"), QStringLiteral("c1"));
        QSignalSpy progress(&f.sync, &LibrarySync::progress);

        QVERIFY(f.sync.start());
        QVERIFY(f.sync.isRunning());
        QVERIFY(!f.sync.start()); // uma rodada por vez
        QVERIFY(f.waitDone());
        QCOMPARE(f.finished.size(), 1);
        QVERIFY(!f.sync.isRunning());
        QVERIFY(progress.size() >= 4);

        QCOMPARE(f.transport.routes(), (QStringList{Settings, Image1, Hymnals, Package2, QStringLiteral("GET /api/v1/hymns/50")}));
        QCOMPARE(f.store.settings().size(), 2);
        QVERIFY(!f.store.settings().first().backgroundImageFile.isEmpty());
        QCOMPARE(f.store.hymnals().size(), 2);
        QCOMPARE(f.store.package(2)->checksum, QStringLiteral("c1"));
        QCOMPARE(f.store.hymn(50)->name, QStringLiteral("Atualizado"));
        QCOMPARE(f.store.allHymns().size(), 3);
    }

    void secondSyncSkipsWhatDidNotChange()
    {
        Fixture f;
        f.prepareCache();
        f.replyServer(QStringLiteral("2026-02-01T08:00:00Z"), QStringLiteral("c1"));
        f.sync.start();
        QVERIFY(f.waitDone());

        f.transport.requests.clear();
        f.replyServer(QStringLiteral("2026-02-01T08:00:00Z"), QStringLiteral("c1"));
        f.sync.start();
        QVERIFY(QTest::qWaitFor([&f] { return f.finished.size() == 2; }, 2000));
        QVERIFY(!f.transport.routes().contains(Image1));
        const ApiRequest packageRequest = f.transport.requests.at(f.transport.routes().indexOf(Package2));
        QCOMPARE(packageRequest.headers.first().second, QByteArray("\"c1\""));
    }

    void changedSettingDownloadsImageAgain()
    {
        Fixture f;
        f.replyServer(QStringLiteral("2026-02-01T08:00:00Z"), QStringLiteral("c1"));
        f.sync.start();
        QVERIFY(f.waitDone());

        f.transport.requests.clear();
        f.replyServer(QStringLiteral("2026-02-05T08:00:00Z"), QStringLiteral("c1"));
        f.sync.start();
        QVERIFY(QTest::qWaitFor([&f] { return f.finished.size() == 2; }, 2000));
        QVERIFY(f.transport.routes().contains(Image1));
    }

    void missingImageFileIsDownloadedAgain()
    {
        Fixture f;
        f.replyServer(QStringLiteral("2026-02-01T08:00:00Z"), QStringLiteral("c1"));
        f.sync.start();
        QVERIFY(f.waitDone());
        QVERIFY(QFile::remove(f.store.imageFile(1)));

        f.transport.requests.clear();
        f.replyServer(QStringLiteral("2026-02-01T08:00:00Z"), QStringLiteral("c1"));
        f.sync.start();
        QVERIFY(QTest::qWaitFor([&f] { return f.finished.size() == 2; }, 2000));
        QVERIFY(f.transport.routes().contains(Image1));
        QVERIFY(!f.store.imageFile(1).isEmpty());
    }

    void imageFailureDoesNotMarkSettingsAsCurrent()
    {
        Fixture f;
        f.transport.replyJson(Settings, 200, samples::dataList({samples::settingJson(1, true)}));
        f.transport.replyOffline(Image1);
        f.sync.start();
        QVERIFY(f.waitDone());
        QCOMPARE(f.failed.size(), 1);
        QVERIFY(f.store.settings().isEmpty());
        QVERIFY(!f.transport.routes().contains(Hymnals));
    }

    void imageNotFoundIsSkipped()
    {
        Fixture f;
        f.transport.replyJson(Settings, 200, samples::dataList({samples::settingJson(1, true)}));
        f.transport.reply(Image1, 404, "{}");
        f.transport.replyJson(Hymnals, 200, samples::dataList({}));
        f.sync.start();
        QVERIFY(f.waitDone());
        QCOMPARE(f.finished.size(), 1);
        QCOMPARE(f.store.settings().size(), 1);
        QVERIFY(f.store.imageFile(1).isEmpty());
    }

    void sessionExpiredStopsTheRound()
    {
        Fixture f;
        QSignalSpy expired(&f.sync, &LibrarySync::sessionExpired);
        f.transport.replyJson(Settings, 401, {});
        f.sync.start();
        QVERIFY(f.waitDone());
        QCOMPARE(expired.size(), 1);
        QCOMPARE(f.failed.size(), 1);
        QCOMPARE(f.transport.routes(), QStringList{Settings});
        QVERIFY(!f.sync.isRunning());
        QVERIFY(f.sync.start()); // pode tentar de novo depois
    }

    void offlineKeepsPreviousCache()
    {
        Fixture f;
        f.prepareCache();
        f.transport.replyOffline(Settings);
        f.sync.start();
        QVERIFY(f.waitDone());
        QCOMPARE(f.failed.size(), 1);
        QVERIFY(!f.failed.first().first().toString().isEmpty());
        QCOMPARE(f.store.hymn(50)->name, QStringLiteral("Antigo"));
        QVERIFY(f.store.isOffline(2));
    }

    void removedItemsLeaveTheCache()
    {
        Fixture f;
        f.prepareCache();
        f.store.saveSettings({ApiJson::settingFromJson(samples::settingJson(1, true))});
        f.store.saveImage(1, {samples::pngBytes(), QStringLiteral("png")});
        f.transport.replyJson(Settings, 200, samples::dataList({}));
        f.transport.replyJson(Hymnals, 200, samples::dataList({samples::hymnalJson(2, QStringLiteral("Harpa"))}));
        f.transport.reply(Package2, 404, "{}");
        f.transport.reply(QStringLiteral("GET /api/v1/hymns/50"), 404, "{}");
        f.sync.start();
        QVERIFY(f.waitDone());
        QCOMPARE(f.finished.size(), 1);
        QVERIFY(!f.store.isOffline(2));
        QVERIFY(!f.store.hymn(50));
        // Configuração que sumiu da conta: marcada, com a imagem, e sem pedir imagem de novo.
        const QList<PresentationSetting> settings = f.store.settings();
        QCOMPARE(settings.size(), 1);
        QVERIFY(settings.constFirst().removed);
        QVERIFY(!f.store.imageFile(1).isEmpty());
        QVERIFY(!f.transport.routes().contains(Image1));
    }

    // Contrato com o servidor: If-None-Match com o checksum guardado; 304 sem corpo = não mudou.
    void notModifiedPackageKeepsTheCache()
    {
        Fixture f;
        f.prepareCache();
        f.replyServer(QStringLiteral("2026-02-01T08:00:00Z"), QStringLiteral("c1"));
        f.sync.start();
        QVERIFY(f.waitDone());
        const std::optional<HymnalPackage> before = f.store.package(2);
        QVERIFY(before);

        f.transport.requests.clear();
        f.transport.replyJson(Settings, 200, samples::dataList({samples::settingJson(1, true, QStringLiteral("2026-02-01T08:00:00Z"))}));
        f.transport.replyJson(Hymnals, 200, samples::dataList({samples::hymnalJson(2, QStringLiteral("Harpa"))}));
        f.transport.reply(Package2, 304, {});
        f.transport.replyJson(QStringLiteral("GET /api/v1/hymns/50"), 200,
            {{QStringLiteral("data"), samples::hymnJson(50, 5, 1, QStringLiteral("Atualizado"))}});
        f.sync.start();
        QVERIFY(QTest::qWaitFor([&f] { return f.finished.size() == 2; }, 2000));
        QVERIFY(f.failed.isEmpty());

        const ApiRequest packageRequest = f.transport.requests.at(f.transport.routes().indexOf(Package2));
        QCOMPARE(packageRequest.headers.first().first, QByteArray("If-None-Match"));
        QCOMPARE(packageRequest.headers.first().second, QByteArray("\"c1\""));
        QVERIFY(f.store.isOffline(2));
        QVERIFY(f.store.package(2) == before);
        QCOMPARE(f.store.hymnsOf(2).size(), 2);
    }

    // Ao sair da conta: a rodada em voo é largada e nada do que chegar depois grava no cache.
    void cancelIgnoresLateReplies()
    {
        Fixture f;
        f.replyServer(QStringLiteral("2026-02-01T08:00:00Z"), QStringLiteral("c1"));
        QSignalSpy running(&f.sync, &LibrarySync::runningChanged);
        QVERIFY(f.sync.start());
        QCOMPARE(f.transport.routes(), QStringList{Settings}); // pedido em voo, resposta pendente

        f.sync.cancel();
        QVERIFY(!f.sync.isRunning());
        QCOMPARE(running.size(), 2);
        QTest::qWait(50); // a resposta das configurações chega e é ignorada

        QVERIFY(f.finished.isEmpty());
        QVERIFY(f.failed.isEmpty());
        QCOMPARE(f.transport.routes(), QStringList{Settings});
        QVERIFY(f.store.settings().isEmpty());
        QVERIFY(f.store.hymnals().isEmpty());

        f.sync.cancel(); // parada: não faz nada
        QCOMPARE(running.size(), 2);

        f.transport.requests.clear();
        f.replyServer(QStringLiteral("2026-02-01T08:00:00Z"), QStringLiteral("c1"));
        QVERIFY(f.sync.start()); // a próxima rodada funciona
        QVERIFY(f.waitDone());
        QCOMPARE(f.finished.size(), 1);
        QCOMPARE(f.store.settings().size(), 2);
    }

    void hymnsOfOfflineHymnalsAreNotFetchedOneByOne()
    {
        Fixture f;
        f.prepareCache();
        f.store.upsertHymn(ApiJson::hymnFromJson(samples::hymnJson(20, 1, 2, QStringLiteral("Da Harpa"))));
        f.replyServer(QStringLiteral("2026-02-01T08:00:00Z"), QStringLiteral("c1"));
        f.sync.start();
        QVERIFY(f.waitDone());
        QVERIFY(!f.transport.routes().contains(QStringLiteral("GET /api/v1/hymns/20")));
    }
};

QTEST_GUILESS_MAIN(TestLibrarySync)
#include "tst_mh_librarysync.moc"
