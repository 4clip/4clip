#include "BibleClient.h"
#include "BibleStore.h"
#include "DownloadSamples.h"
#include "LoadedVersions.h"
#include "VersionDownloads.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip::biblia;
using fourclip::plugincommon::FakeTransport;
using State = VersionDownloads::State;

namespace {

const QString Mini = QStringLiteral("mini");

QByteArray revisedMini()
{
    QJsonObject root = samples::miniJson();
    QJsonObject version = root.value(QLatin1String("version")).toObject();
    version.insert(QLatin1String("revision"), QStringLiteral("2"));
    root.insert(QLatin1String("version"), version);
    return samples::toBytes(root);
}

// Client, disco e versões carregadas de verdade, com a rede no FakeTransport.
struct Fixture
{
    QTemporaryDir dir;
    FakeTransport transport;
    BibleClient client{&transport};
    BibleStore store{dir.path()};
    LoadedVersions loaded{&store};
    VersionDownloads downloads{&client, &store, &loaded};

    bool refresh(const QString &checksum)
    {
        transport.replyJson(samples::VersionsRoute, 200, samples::versionsBody({samples::versionJson(Mini, checksum)}));
        QSignalSpy changed(&downloads, &VersionDownloads::changed);
        downloads.refreshCatalog();
        return changed.wait();
    }

    bool download(const QByteArray &body)
    {
        samples::replyPackage(transport, Mini, body);
        QSignalSpy changed(&downloads, &VersionDownloads::changed);
        downloads.download(Mini);
        return changed.size() == 1 && downloads.state(Mini) == State::Downloading && changed.wait();
    }
};

} // namespace

class DownloadsTest : public QObject
{
    Q_OBJECT

private slots:
    void availableDownloadingInstalled()
    {
        Fixture f;
        QVERIFY(f.refresh(QStringLiteral("sum-1")));
        QVERIFY(!f.downloads.catalogOffline());
        QCOMPARE(f.downloads.versions().size(), 1);
        QCOMPARE(f.downloads.state(Mini), State::Available);
        QSignalSpy loaded(&f.loaded, &LoadedVersions::loaded);
        QVERIFY(f.download(samples::miniBytes()));
        QCOMPARE(f.downloads.state(Mini), State::Installed);
        QCOMPARE(f.downloads.lastError(Mini), BibleError::None);
        QCOMPARE(f.store.installedVersion(Mini)->info.checksum, QStringLiteral("sum-1"));
        QVERIFY(loaded.size() == 1 || loaded.wait()); // carregada em memória depois do download
        QVERIFY(f.loaded.get(Mini));
    }

    void newChecksumMeansUpdateAndReloads()
    {
        Fixture f;
        QVERIFY(f.refresh(QStringLiteral("sum-1")));
        QSignalSpy loaded(&f.loaded, &LoadedVersions::loaded);
        QVERIFY(f.download(samples::miniBytes()));
        QVERIFY(loaded.size() == 1 || loaded.wait());
        QVERIFY(f.refresh(QStringLiteral("sum-2")));
        QCOMPARE(f.downloads.state(Mini), State::UpdateAvailable);

        f.transport.requests.clear();
        QVERIFY(f.download(revisedMini()));
        QCOMPARE(f.transport.requests.first().headers.first().second, QByteArrayLiteral("\"sum-1\""));
        QCOMPARE(f.downloads.state(Mini), State::Installed);
        QCOMPARE(f.store.installedVersion(Mini)->info.checksum, QStringLiteral("sum-2"));
        QVERIFY(loaded.size() == 2 || loaded.wait()); // recarregada: a versão antiga saiu da memória
        QCOMPARE(f.loaded.get(Mini)->package.version().revision, QStringLiteral("2"));
    }

    void notModifiedKeepsTheInstalledVersion()
    {
        Fixture f;
        QVERIFY(f.refresh(QStringLiteral("sum-1")));
        QVERIFY(f.download(samples::miniBytes()));
        f.transport.reply(samples::packageRoute(Mini), 304, {});
        QSignalSpy changed(&f.downloads, &VersionDownloads::changed);
        f.downloads.download(Mini);
        QVERIFY(changed.wait());
        QCOMPARE(f.downloads.state(Mini), State::Installed);
        QCOMPARE(f.downloads.lastError(Mini), BibleError::None);
    }

    void offlineKeepsTheLastCatalog()
    {
        Fixture f;
        QVERIFY(f.refresh(QStringLiteral("sum-1")));
        f.transport.replyOffline(samples::VersionsRoute);
        QSignalSpy changed(&f.downloads, &VersionDownloads::changed);
        f.downloads.refreshCatalog();
        QVERIFY(changed.wait());
        QVERIFY(f.downloads.catalogOffline());
        QCOMPARE(f.downloads.versions().size(), 1);
        QCOMPARE(f.downloads.versions().first().id, Mini);
    }

    void failedDownload()
    {
        Fixture f;
        QVERIFY(f.refresh(QStringLiteral("sum-1")));
        f.transport.reply(samples::packageRoute(Mini), 429, {});
        QSignalSpy changed(&f.downloads, &VersionDownloads::changed);
        f.downloads.download(Mini);
        f.downloads.download(Mini); // já baixando: ignorado
        QVERIFY(changed.wait());
        QCOMPARE(f.transport.requests.size(), 2); // a lista e um pacote
        QCOMPARE(f.downloads.state(Mini), State::Failed);
        QCOMPARE(f.downloads.lastError(Mini), BibleError::Throttled);
        QVERIFY(f.store.installed().isEmpty());
    }

    void removeGoesBackToAvailable()
    {
        Fixture f;
        QVERIFY(f.refresh(QStringLiteral("sum-1")));
        QSignalSpy loaded(&f.loaded, &LoadedVersions::loaded);
        QVERIFY(f.download(samples::miniBytes()));
        QVERIFY(loaded.size() == 1 || loaded.wait());
        QVERIFY(f.downloads.remove(Mini));
        QCOMPARE(f.downloads.state(Mini), State::Available);
        QVERIFY(!f.loaded.get(Mini));
        QVERIFY(!f.downloads.remove(Mini));
    }

    void installedVersionOutsideTheCatalogIsListed()
    {
        Fixture f;
        QVERIFY(f.download(samples::miniBytes()));
        QCOMPARE(f.downloads.versions().size(), 1);
        QCOMPARE(f.downloads.state(Mini), State::Installed); // sem lista: nada a comparar
    }
};

QTEST_GUILESS_MAIN(DownloadsTest)
#include "tst_bb_downloads.moc"
