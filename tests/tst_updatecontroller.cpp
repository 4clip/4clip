#include "UpdateController.h"
#include "UpdateInstaller.h"
#include "UpdateNetwork.h"
#include "UpdateTestSupport.h"

#include <QDir>
#include <QFile>
#include <QHash>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <utility>

using namespace fourclip;
using namespace updatetest;

namespace {

const QUrl FeedUrl(QStringLiteral("https://example.org/4clip-update.json"));
const QUrl PackageUrl(QStringLiteral("https://example.org/4clip-test.pkg"));
const QByteArray Package(4096, 'p');

// Responde pelo endereço; o que não está no mapa falha (sem internet). `hold` segura o
// download até release(), para o teste mexer no meio.
class FakeTransfer : public UpdateTransfer
{
public:
    FakeTransfer(QByteArray body, bool ok, QString file, QObject *parent)
        : UpdateTransfer(parent), m_body(std::move(body)), m_ok(ok), m_file(std::move(file))
    {
    }

    void finishNow()
    {
        if (m_aborted)
            return;
        if (!m_file.isEmpty()) {
            QFile out(m_file);
            if (out.open(QIODevice::WriteOnly))
                out.write(m_body);
        }
        m_received = m_ok ? m_body.size() : 0;
        emit progress(m_received);
        emit finished();
    }
    void abort() override { m_aborted = true; }
    bool failed() const override { return !m_ok; }
    QString errorText() const override { return m_ok ? QString() : QStringLiteral("sem rede"); }
    qint64 received() const override { return m_received; }
    QByteArray data() const override { return m_body; }
    QByteArray sha256() const override { return QCryptographicHash::hash(m_body, QCryptographicHash::Sha256); }

private:
    QByteArray m_body;
    bool m_ok = true;
    QString m_file;
    qint64 m_received = 0;
    bool m_aborted = false;
};

class FakeNetwork : public UpdateNetwork
{
public:
    QHash<QUrl, QByteArray> files;
    bool holdDownloads = false;
    QList<QPointer<FakeTransfer>> held;
    int requests = 0;

    UpdateTransfer *fetch(const QUrl &url, qint64, QObject *parent) override { return respond(url, {}, parent); }
    UpdateTransfer *download(const QUrl &url, const QString &filePath, qint64, QObject *parent) override
    {
        return respond(url, filePath, parent);
    }
    void release()
    {
        for (const auto &transfer : std::exchange(held, {}))
            if (transfer)
                transfer->finishNow();
    }

private:
    UpdateTransfer *respond(const QUrl &url, const QString &file, QObject *parent)
    {
        ++requests;
        auto *transfer = new FakeTransfer(files.value(url), files.contains(url), file, parent);
        if (holdDownloads && !file.isEmpty())
            held.append(transfer);
        else
            QTimer::singleShot(0, transfer, &FakeTransfer::finishNow);
        return transfer;
    }
};

class FakeInstaller : public UpdateInstaller
{
public:
    Block blocked = Block::None;
    QStringList started; // "<pacote>|relaunch" ou "<pacote>|closed"

    Block block() const override { return blocked; }
    bool start(const QString &packagePath, AfterInstall after) override
    {
        started.append(packagePath + (after == AfterInstall::Relaunch ? QStringLiteral("|relaunch") : QStringLiteral("|closed")));
        return true;
    }
};

} // namespace

// Regras da atualização (App.updates) com feed, rede e instalador falsos: procurar, pular versão,
// a procura diária, baixar e instalar só fora do ar, e o que acontece ao fechar.
class TestUpdateController : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    std::unique_ptr<QSettings> m_settings;
    TestKey m_key;
    FakeNetwork m_network;
    FakeInstaller m_installer;
    QDateTime m_now = QDateTime(QDate(2026, 12, 6), QTime(18, 0));
    std::unique_ptr<UpdateController> m_updates;

    QString downloads() const { return m_dir.filePath(QStringLiteral("downloads")); }

    void publish(const QString &version, const QByteArray &package = Package)
    {
        const QByteArray feed = feedJson(version, PackageUrl, package);
        m_network.files.insert(FeedUrl, feed);
        m_network.files.insert(QUrl(FeedUrl.toString() + QStringLiteral(".sig")), m_key.sign(feed));
        m_network.files.insert(PackageUrl, Package);
    }

    void create(UpdateConfig config)
    {
        m_updates = std::make_unique<UpdateController>(
            UpdateController::Dependencies {m_settings.get(), std::make_unique<ForwardingNetwork>(m_network),
                                            std::make_unique<ForwardingInstaller>(m_installer), std::move(config),
                                            downloads(), [this] { return m_now; }});
    }

    void create() { create(updatetest::config(FeedUrl, m_key)); }

    bool waitFor(UpdateController::State state)
    {
        return QTest::qWaitFor([&] { return m_updates->state() == state; }, 2000);
    }

    void becomeReady()
    {
        m_updates->checkNow();
        QVERIFY(waitFor(UpdateController::State::Available));
        QVERIFY(m_updates->download());
        QVERIFY(waitFor(UpdateController::State::Ready));
    }

private slots:
    void init()
    {
        m_settings = std::make_unique<QSettings>(m_dir.filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        m_settings->clear();
        m_network.files.clear();
        m_network.held.clear();
        m_network.holdDownloads = false;
        m_network.requests = 0;
        m_installer.blocked = UpdateInstaller::Block::None;
        m_installer.started.clear();
        publish(QStringLiteral("0.1.3"));
        create();
    }

    void cleanup() { m_updates.reset(); }

    void withoutKeyOrPackageItIsUnavailable()
    {
        UpdateConfig config = updatetest::config(FeedUrl, m_key);
        config.keys = {};
        create(config);
        QCOMPARE(m_updates->state(), UpdateController::State::Unavailable);
        m_updates->checkNow();
        QCOMPARE(m_network.requests, 0);
    }

    void manualCheckFindsTheNewVersion()
    {
        m_updates->checkNow();
        QCOMPARE(m_updates->state(), UpdateController::State::Checking);
        QVERIFY(waitFor(UpdateController::State::Available));
        QCOMPARE(m_updates->availableVersion(), QStringLiteral("0.1.3"));
        QCOMPARE(m_updates->notes(), QStringLiteral("Novidade um\nCorreção dois"));
        QCOMPARE(m_updates->packageSize(), double(Package.size()));
        QVERIFY(m_updates->announce());
        QCOMPARE(m_updates->lastChecked(), m_now);
    }

    void sameOrOlderVersionIsUpToDate()
    {
        publish(QStringLiteral("0.1.2"));
        m_updates->checkNow();
        QVERIFY(waitFor(UpdateController::State::UpToDate));
        QVERIFY(!m_updates->announce());
    }

    void offlineKeepsWhatWasKnown()
    {
        m_network.files.clear();
        m_updates->checkNow();
        QVERIFY(waitFor(UpdateController::State::Idle));
        QCOMPARE(m_updates->problem(), UpdateController::Problem::Offline);
        QVERIFY(!m_updates->lastChecked().isValid()); // tenta de novo na próxima hora
    }

    void tamperedFeedIsRefused()
    {
        m_network.files[FeedUrl].replace("0.1.3", "9.9.9");
        m_updates->checkNow();
        QVERIFY(waitFor(UpdateController::State::Idle));
        QCOMPARE(m_updates->problem(), UpdateController::Problem::BadSignature);
        QVERIFY(m_updates->availableVersion().isEmpty());
    }

    void skippedVersionOnlyShowsOnManualCheck()
    {
        m_updates->checkNow();
        QVERIFY(waitFor(UpdateController::State::Available));
        m_updates->skipVersion();
        QVERIFY(!m_updates->announce());

        m_now = m_now.addDays(1);
        create(); // outro dia: a procura automática acha a mesma versão e não avisa
        m_updates->runScheduledCheck();
        QVERIFY(waitFor(UpdateController::State::Available));
        QVERIFY(!m_updates->announce());

        m_updates->checkNow();
        QVERIFY(QTest::qWaitFor([this] { return m_updates->announce(); }, 2000));

        publish(QStringLiteral("0.1.4")); // versão seguinte: avisa de novo
        m_now = m_now.addDays(1);
        create();
        m_updates->runScheduledCheck();
        QVERIFY(waitFor(UpdateController::State::Available));
        QVERIFY(m_updates->announce());
    }

    void scheduledCheckRunsOncePerDayAndCanBeTurnedOff()
    {
        m_updates->runScheduledCheck();
        QVERIFY(waitFor(UpdateController::State::Available));
        const int requests = m_network.requests;

        m_now = m_now.addSecs(UpdateController::CheckIntervalSecs - 60);
        m_updates->runScheduledCheck();
        QCOMPARE(m_network.requests, requests);

        m_now = m_now.addSecs(120);
        m_updates->setAutoCheck(false);
        m_updates->runScheduledCheck();
        QCOMPARE(m_network.requests, requests);
        QCOMPARE(m_settings->value(QStringLiteral("updates/autoCheck")).toBool(), false);

        m_updates->setAutoCheck(true);
        m_updates->runScheduledCheck();
        QCOMPARE(m_updates->state(), UpdateController::State::Checking);
    }

    void downloadIsRefusedOnAir()
    {
        m_updates->checkNow();
        QVERIFY(waitFor(UpdateController::State::Available));
        m_updates->setOnAir(true);
        QVERIFY(!m_updates->canDownload());
        QVERIFY(!m_updates->download());
        QCOMPARE(m_updates->state(), UpdateController::State::Available);
        QCOMPARE(m_network.requests, 2); // só o feed e a assinatura
    }

    void goingOnAirStopsTheDownload()
    {
        m_network.holdDownloads = true;
        m_updates->checkNow();
        QVERIFY(waitFor(UpdateController::State::Available));
        QVERIFY(m_updates->download());
        QCOMPARE(m_updates->state(), UpdateController::State::Downloading);

        m_updates->setOnAir(true);
        QCOMPARE(m_updates->state(), UpdateController::State::Available);
        QVERIFY(m_updates->interruptedByLive());
        m_network.release(); // a resposta que chegaria depois não vale mais
        QTest::qWait(20);
        QCOMPARE(m_updates->state(), UpdateController::State::Available);
        QVERIFY(QDir(downloads()).entryList(QDir::Files).isEmpty());

        m_updates->setOnAir(false);
        m_network.holdDownloads = false;
        QVERIFY(m_updates->download());
        QVERIFY(!m_updates->interruptedByLive());
        QVERIFY(waitFor(UpdateController::State::Ready));
    }

    void corruptPackageIsDiscarded()
    {
        m_network.files[PackageUrl] = QByteArray(4096, 'x');
        m_updates->checkNow();
        QVERIFY(waitFor(UpdateController::State::Available));
        QVERIFY(m_updates->download());
        QVERIFY(QTest::qWaitFor([this] { return m_updates->problem() == UpdateController::Problem::CorruptDownload; }, 2000));
        QCOMPARE(m_updates->state(), UpdateController::State::Available);
        QVERIFY(QDir(downloads()).entryList(QDir::Files).isEmpty());
    }

    void readyInstallsOnlyWhenClosingAndNothingOnAir()
    {
        becomeReady();
        const QString package = QDir(downloads()).filePath(QStringLiteral("4clip-test.pkg"));
        QVERIFY(QFile::exists(package));

        m_updates->setOnAir(true);
        QSignalSpy quit(m_updates.get(), &UpdateController::quitRequested);
        QVERIFY(!m_updates->installNow());
        QCOMPARE(quit.count(), 0);
        m_updates->applyOnQuit();
        QVERIFY(m_installer.started.isEmpty());

        m_updates->setOnAir(false);
        m_updates->applyOnQuit(); // fechou sem pedir: instala e fica fechado
        QCOMPARE(m_installer.started, QStringList {package + QStringLiteral("|closed")});
    }

    void restartAndInstallReopensTheNewVersion()
    {
        becomeReady();
        QSignalSpy quit(m_updates.get(), &UpdateController::quitRequested);
        QVERIFY(m_updates->installNow());
        QCOMPARE(quit.count(), 1);
        m_updates->applyOnQuit();
        QCOMPARE(m_installer.started.size(), 1);
        QVERIFY(m_installer.started.first().endsWith(QStringLiteral("|relaunch")));
    }

    void closingWithoutReadyVersionInstallsNothing()
    {
        m_updates->checkNow();
        QVERIFY(waitFor(UpdateController::State::Available));
        m_updates->applyOnQuit();
        QVERIFY(m_installer.started.isEmpty());
    }

    void blockedCopyDoesNotDownload()
    {
        m_installer.blocked = UpdateInstaller::Block::ReadOnlyLocation;
        create();
        QCOMPARE(m_updates->installBlock(), UpdateController::InstallBlock::ReadOnlyLocation);
        m_updates->checkNow();
        QVERIFY(waitFor(UpdateController::State::Available));
        QVERIFY(m_updates->announce()); // avisa (a tela aponta o site), mas não baixa
        QVERIFY(!m_updates->download());
    }

    void leftoverDownloadsAreRemovedOnStart()
    {
        QDir().mkpath(downloads());
        QFile old(QDir(downloads()).filePath(QStringLiteral("4clip-velho.pkg.part")));
        QVERIFY(old.open(QIODevice::WriteOnly));
        old.close();
        create();
        QVERIFY(QDir(downloads()).entryList(QDir::Files).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestUpdateController)
#include "tst_updatecontroller.moc"
