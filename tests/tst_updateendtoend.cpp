#include "QtUpdateNetwork.h"
#include "ScriptUpdateInstaller.h"
#include "UpdateController.h"
#include "UpdateTestSupport.h"

#include <QDir>
#include <QFile>
#include <QHttpServer>
#include <QHttpServerResponse>
#include <QNetworkAccessManager>
#include <QProcess>
#include <QSettings>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTest>

using namespace airo;
using namespace updatetest;

namespace {

// Só registra: a troca de verdade roda o auxiliar no fim do teste, com um processo já encerrado
// no lugar do Airo (o auxiliar espera o Airo fechar).
class RecordingInstaller : public UpdateInstaller
{
public:
    QString package;
    Block block() const override { return Block::None; }
    bool start(const QString &packagePath, AfterInstall) override
    {
        package = packagePath;
        return true;
    }
};

[[maybe_unused]] qint64 finishedProcessId()
{
    QProcess process;
    qint64 pid = 0;
    QObject::connect(&process, &QProcess::started, [&] { pid = process.processId(); });
#ifdef Q_OS_WIN
    process.start(QStringLiteral("cmd.exe"), {QStringLiteral("/c"), QStringLiteral("exit")});
#else
    process.start(QStringLiteral("/bin/sh"), {QStringLiteral("-c"), QStringLiteral("exit 0")});
#endif
    process.waitForFinished();
    return pid;
}

} // namespace

// Ponta a ponta, sem nada de produção: um feed de teste servido por HTTP em 127.0.0.1, assinado
// com uma chave Ed25519 gerada só para este teste, a rede de verdade (QtUpdateNetwork) e o pacote
// conferido. No Linux e no macOS, o auxiliar do AppImage troca um arquivo de verdade no fim.
class TestUpdateEndToEnd : public QObject
{
    Q_OBJECT

private:
    QHttpServer m_server;
    QTcpServer *m_tcp = nullptr;
    QTemporaryDir m_dir;
    TestKey m_key;
    QByteArray m_feed;
    QByteArray m_signature;
    QByteArray m_package;
    QByteArray m_servedPackage;
    QNetworkAccessManager m_access;
    std::unique_ptr<QtUpdateNetwork> m_network;
    RecordingInstaller m_installer;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<UpdateController> m_updates;

    QUrl url(const QString &path) const
    {
        return QUrl(QStringLiteral("http://127.0.0.1:%1/%2").arg(m_tcp->serverPort()).arg(path));
    }

    void publish(const TestKey &signer)
    {
        m_package = QByteArray(256 * 1024, '\0');
        for (qsizetype i = 0; i < m_package.size(); ++i)
            m_package[i] = char(i * 31 % 251);
        m_servedPackage = m_package;
        m_feed = feedJson(QStringLiteral("0.2.0"), url(QStringLiteral("Airo-test.pkg")), m_package);
        m_signature = signer.sign(m_feed);
    }

    bool waitFor(UpdateController::State state)
    {
        return QTest::qWaitFor([&] { return m_updates->state() == state; }, 10000);
    }

private slots:
    void initTestCase()
    {
        m_server.route(QStringLiteral("/airo-update.json"), [this] { return QHttpServerResponse(m_feed); });
        m_server.route(QStringLiteral("/airo-update.json.sig"), [this] { return QHttpServerResponse(m_signature); });
        m_server.route(QStringLiteral("/Airo-test.pkg"), [this] {
            return QHttpServerResponse(QByteArrayLiteral("application/octet-stream"), m_servedPackage);
        });
        m_tcp = new QTcpServer(this);
        QVERIFY(m_tcp->listen(QHostAddress::LocalHost));
        QVERIFY(m_server.bind(m_tcp));
        m_network = std::make_unique<QtUpdateNetwork>(&m_access);
    }

    void init()
    {
        publish(m_key);
        m_installer.package.clear();
        m_settings = std::make_unique<QSettings>(m_dir.filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        m_settings->clear();
        m_updates = std::make_unique<UpdateController>(UpdateController::Dependencies {
            m_settings.get(), m_network.get(), &m_installer, config(url(QStringLiteral("airo-update.json")), m_key),
            m_dir.filePath(QStringLiteral("downloads")), {}});
    }

    void cleanup() { m_updates.reset(); }

    void findsDownloadsVerifiesAndInstalls()
    {
        m_updates->checkNow();
        QVERIFY(waitFor(UpdateController::State::Available));
        QCOMPARE(m_updates->availableVersion(), QStringLiteral("0.2.0"));
        QVERIFY(m_updates->download());
        QVERIFY(waitFor(UpdateController::State::Ready));
        QCOMPARE(m_updates->received(), double(m_package.size()));

        m_updates->applyOnQuit();
        QFile downloaded(m_installer.package);
        QVERIFY(downloaded.open(QIODevice::ReadOnly));
        QCOMPARE(downloaded.readAll(), m_package);
        downloaded.close();
#ifndef Q_OS_WIN
        // O auxiliar do AppImage é só sh, cp e mv: roda igual no macOS.
        const QString target = m_dir.filePath(QStringLiteral("Airo.AppImage"));
        QFile old(target);
        QVERIFY(old.open(QIODevice::WriteOnly));
        old.write("versão antiga");
        old.close();
        UpdateInstallPlan plan;
        plan.block = UpdateInstaller::Block::None;
        plan.target = target;
        plan.scriptResource = QStringLiteral(":/update/install-linux.sh");
        plan.program = QStringLiteral("/bin/sh");
        const QString script = m_dir.filePath(QStringLiteral("install-linux.sh"));
        QVERIFY(QFile::copy(plan.scriptResource, script));
        QStringList args = ScriptUpdateInstaller(plan, m_dir.path())
                               .arguments(script, m_installer.package, UpdateInstaller::AfterInstall::StayClosed);
        args[1] = QString::number(finishedProcessId()); // o "Airo" que já fechou
        QCOMPARE(QProcess::execute(plan.program, args), 0);
        QFile installed(target);
        QVERIFY(installed.open(QIODevice::ReadOnly));
        QCOMPARE(installed.readAll(), m_package);
        QVERIFY(installed.permissions().testFlag(QFile::ExeOwner));
        QVERIFY(!QFile::exists(m_installer.package));
#endif
    }

    void packageChangedOnTheServerIsRefused()
    {
        m_servedPackage[100] = char(m_servedPackage[100] ^ 0x55); // mesmo tamanho, outro conteúdo
        m_updates->checkNow();
        QVERIFY(waitFor(UpdateController::State::Available));
        QVERIFY(m_updates->download());
        QVERIFY(QTest::qWaitFor([this] { return m_updates->problem() == UpdateController::Problem::CorruptDownload; }, 10000));
        QCOMPARE(m_updates->state(), UpdateController::State::Available);
        m_updates->applyOnQuit();
        QVERIFY(m_installer.package.isEmpty());
    }

    void feedSignedWithAnotherKeyIsRefused()
    {
        publish(TestKey()); // chave que este Airo não conhece
        m_updates->checkNow();
        QVERIFY(waitFor(UpdateController::State::Idle));
        QCOMPARE(m_updates->problem(), UpdateController::Problem::BadSignature);
    }

    void missingFeedIsOffline()
    {
        m_updates.reset();
        m_updates = std::make_unique<UpdateController>(UpdateController::Dependencies {
            m_settings.get(), m_network.get(), &m_installer, config(url(QStringLiteral("nao-existe.json")), m_key),
            m_dir.filePath(QStringLiteral("downloads")), {}});
        m_updates->checkNow();
        QVERIFY(waitFor(UpdateController::State::Idle));
        QCOMPARE(m_updates->problem(), UpdateController::Problem::Offline);
    }
};

QTEST_GUILESS_MAIN(TestUpdateEndToEnd)
#include "tst_updateendtoend.moc"
