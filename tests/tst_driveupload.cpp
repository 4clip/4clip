#include "CloudTestRig.h"
#include "FakeGoogleServer.h"

#include <QNetworkReply>
#include <QSignalSpy>
#include <QTest>

using namespace take;
using take::test::FakeCloudClock;
using take::test::FakeGoogleServer;

namespace {

constexpr int NetworkWaitMs = 10000;
constexpr qint64 ChunkSize = 2 * FakeGoogleServer::Alignment; // 512 KiB
const QString Preset = QStringLiteral("Evento de domingo");

// O que os testes do Drive montam: Google falso, relógio falso, QSettings e fila num
// diretório temporário, segredos em memória e um "navegador" que só guarda o endereço.
struct DriveRig
{
    QTemporaryDir dir;
    FakeGoogleServer server;
    FakeCloudClock clock;
    QNetworkAccessManager network;
    MemorySecretStore secrets;
    std::unique_ptr<QSettings> settings {
        std::make_unique<QSettings>(dir.filePath(QStringLiteral("settings.ini")), QSettings::IniFormat)};
    std::unique_ptr<CloudUploadController> controller;
    QList<QUrl> browserOpened;
    QString folderId = server.addFolder(QStringLiteral("Take"));

    void createController(const GoogleAppCredentials &app)
    {
        controller = std::make_unique<CloudUploadController>(CloudUploadController::Dependencies {settings.get(),
            &secrets, &network, &clock, dir.filePath(QStringLiteral("fila.json")), {}, app, server.endpoints(),
            [this](const QUrl &url) { browserOpened.append(url); }, {ChunkSize}});
    }
    void createController() { createController(server.credentials()); }
    DriveAuth *account() const { return controller->googleAccount(); }

    // Conecta a conta de ponta a ponta: o app abre o "navegador", o Google falso devolve o code
    // ao retorno local e o app troca o code pelo token.
    bool connectAccount()
    {
        QSignalSpy connected(account(), &DriveAuth::connectedChanged);
        account()->connectAccount();
        if (browserOpened.isEmpty())
            return false;
        const QUrl redirect = server.authorize(browserOpened.constLast());
        if (redirect.isEmpty())
            return false;
        QNetworkReply *reply = network.get(QNetworkRequest(redirect));
        QObject::connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
        return connected.wait(NetworkWaitMs) && account()->isConnected();
    }

    void enableDrive()
    {
        CloudSettings cloud;
        cloud.enabled = true;
        cloud.destinationId = QStringLiteral("drive");
        cloud.drive = {folderId, QStringLiteral("Take")};
        controller->setSettings(cloud);
    }

    QString makeFile(const QString &name, qint64 size) const
    {
        QByteArray data(size, Qt::Uninitialized);
        for (qint64 i = 0; i < size; ++i)
            data[i] = static_cast<char>((i * 13 + i / 5) & 0xFF);
        const QString path = dir.filePath(name);
        QFile file(path);
        if (file.open(QIODevice::WriteOnly))
            file.write(data);
        return path;
    }

    UploadJob onlyJob() const { return controller->queue()->jobs().value(0); }
};

} // namespace

// Google Drive contra um Google falso em 127.0.0.1: OAuth com PKCE de ponta a ponta, refresh
// token só no cofre, renovação do access token, envio resumable com queda e retomada, sessão
// expirada, md5 conferido, pastas, desconectar e o Take sem client ID.
class TestDriveUpload : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<DriveRig> rig;

    QString enqueue(const QString &name, qint64 size)
    {
        const QString path = rig->makeFile(name, size);
        return rig->controller->enqueue(path, UploadJob::Kind::Program, Preset) ? path : QString();
    }

    QByteArray uploadedData() const
    {
        const auto files = rig->server.filesIn(rig->folderId);
        return files.isEmpty() ? QByteArray() : files.first().data;
    }

    static QByteArray contents(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

private slots:
    void init()
    {
        rig = std::make_unique<DriveRig>();
        QVERIFY(rig->server.isListening());
        rig->createController();
    }

    void cleanup() { rig.reset(); }

    void connectsWithPkceAndKeepsRefreshTokenOnlyInTheVault()
    {
        QVERIFY(rig->connectAccount());

        QCOMPARE(rig->server.pkceChecks, 1);
        const QUrlQuery query(rig->browserOpened.constLast());
        QCOMPARE(query.queryItemValue(QStringLiteral("code_challenge_method")), QStringLiteral("S256"));
        QCOMPARE(rig->secrets.read(DriveAuth::refreshTokenKey()), rig->server.refreshToken);
        QVERIFY(!rig->account()->isConnecting());
        rig->enableDrive();
        rig->settings->sync();
        QVERIFY(!contents(rig->settings->fileName()).contains(rig->server.refreshToken.toUtf8()));
        QVERIFY(!contents(rig->settings->fileName()).contains("acesso-"));
    }

    void refusesAnAuthorizationCodeWithoutTheRightVerifier()
    {
        QSignalSpy failed(rig->account(), &DriveAuth::connectFailed);
        rig->account()->connectAccount();
        QVERIFY(!rig->browserOpened.isEmpty());
        QUrl redirect = rig->server.authorize(rig->browserOpened.constLast());
        QUrlQuery query(redirect);
        query.removeAllQueryItems(QStringLiteral("code"));
        query.addQueryItem(QStringLiteral("code"), QStringLiteral("code-roubado"));
        redirect.setQuery(query);
        QNetworkReply *reply = rig->network.get(QNetworkRequest(redirect));
        connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
        QVERIFY(failed.wait(NetworkWaitMs));
        QVERIFY(!rig->account()->isConnected());
        QCOMPARE(rig->server.pkceChecks, 0);
        QVERIFY(rig->secrets.read(DriveAuth::refreshTokenKey()).isEmpty());
    }

    void uploadsResumableAndVerifiesTheMd5()
    {
        QVERIFY(rig->connectAccount());
        rig->enableDrive();
        QSignalSpy uploaded(rig->controller.get(), &CloudUploadController::uploaded);
        const QString path = enqueue(QStringLiteral("Gravação 1.mp4"), 2 * ChunkSize + 1000);
        QVERIFY(!path.isEmpty());
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, NetworkWaitMs);

        QCOMPARE(uploadedData(), contents(path));
        QCOMPARE(rig->server.filesIn(rig->folderId).first().name, QStringLiteral("Gravação 1.mp4"));
        const auto puts = rig->server.requestsTo(QStringLiteral("/upload/session/"), "PUT");
        QCOMPARE(puts.size(), 3);
        QCOMPARE(puts.at(1).headers.value("content-range"), "bytes 524288-1048575/" + QByteArray::number(2 * ChunkSize + 1000));
        QCOMPARE(rig->server.requestsTo(QStringLiteral("/drive/v3/files/arquivo-"), "GET").size(), 1);

        const UploadJob job = rig->onlyJob();
        QCOMPARE(uploaded.size(), 1);
        QCOMPARE(job.location.provider, QStringLiteral("drive"));
        QCOMPARE(job.location.container, QStringLiteral("Take"));
        QVERIFY(job.location.link.startsWith(u"https://drive.example/file/d/arquivo-"));
        QVERIFY(rig->server.sessions.isEmpty());
    }

    void resumesFromWhatTheDriveKeptAfterTheConnectionDrops()
    {
        QVERIFY(rig->connectAccount());
        rig->enableDrive();
        rig->server.dropChunk = 2;
        const QString path = enqueue(QStringLiteral("Gravação 2.mp4"), 3 * ChunkSize + 500);
        QTRY_VERIFY_WITH_TIMEOUT(rig->onlyJob().attempts == 1, NetworkWaitMs);
        QCOMPARE(rig->onlyJob().bytesSent, ChunkSize);

        rig->clock.advance(UploadJob::retryDelayMs(1));
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, NetworkWaitMs);

        QCOMPARE(uploadedData(), contents(path));
        // A pergunta "bytes */total" mostrou os 256 KiB que ficaram do pedaço que caiu.
        const auto puts = rig->server.requestsTo(QStringLiteral("/upload/session/"), "PUT");
        const auto status = std::find_if(puts.cbegin(), puts.cend(),
            [](const auto &request) { return request.headers.value("content-range").startsWith("bytes */"); });
        QVERIFY(status != puts.cend());
        QCOMPARE(std::next(status)->headers.value("content-range").split('-').first(),
            "bytes " + QByteArray::number(ChunkSize + FakeGoogleServer::Alignment));
        QCOMPARE(rig->server.requestsTo(QStringLiteral("/upload/drive/v3/files"), "POST").size(), 1);
    }

    void resumesAfterTheAppIsClosed()
    {
        QVERIFY(rig->connectAccount());
        rig->enableDrive();
        rig->server.dropChunk = 2;
        const QString path = enqueue(QStringLiteral("Gravação 3.mp4"), 2 * ChunkSize + 10);
        QTRY_VERIFY_WITH_TIMEOUT(rig->onlyJob().attempts == 1, NetworkWaitMs);

        rig->controller.reset(); // fecha o app: o refresh token fica no cofre, a sessão na fila
        rig->createController();
        QVERIFY(rig->account()->isConnected());
        const int refreshesBefore = rig->server.refreshes;
        rig->clock.advance(UploadJob::retryDelayMs(1));
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, NetworkWaitMs);

        QCOMPARE(uploadedData(), contents(path));
        QCOMPARE(rig->server.refreshes, refreshesBefore + 1);
        QCOMPARE(rig->server.requestsTo(QStringLiteral("/upload/drive/v3/files"), "POST").size(), 1);
    }

    void startsOverWhenTheSessionExpired()
    {
        QVERIFY(rig->connectAccount());
        rig->enableDrive();
        rig->server.dropChunk = 1;
        const QString path = enqueue(QStringLiteral("Gravação 4.mp4"), ChunkSize + 10);
        QTRY_VERIFY_WITH_TIMEOUT(rig->onlyJob().attempts == 1, NetworkWaitMs);

        rig->server.sessions.clear();
        rig->clock.advance(UploadJob::retryDelayMs(1));
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, NetworkWaitMs);

        QCOMPARE(uploadedData(), contents(path));
        QCOMPARE(rig->server.requestsTo(QStringLiteral("/upload/drive/v3/files"), "POST").size(), 2);
    }

    void renewsTheAccessTokenWhenItExpiresOrIsRefused()
    {
        QVERIFY(rig->connectAccount());
        rig->enableDrive();
        QSignalSpy tested(rig->controller.get(), &CloudUploadController::connectionTested);
        rig->controller->testConnection();
        QVERIFY(tested.wait(NetworkWaitMs));
        QCOMPARE(tested.takeFirst().first().toBool(), true);
        QCOMPARE(rig->server.refreshes, 0);

        rig->clock.advance(DriveAuth::DefaultLifetimeMs);
        rig->controller->testConnection();
        QVERIFY(tested.wait(NetworkWaitMs));
        QCOMPARE(tested.takeFirst().first().toBool(), true);
        QCOMPARE(rig->server.refreshes, 1);

        rig->server.validTokens.clear(); // o Drive recusa o token antes da hora
        rig->controller->testConnection();
        QVERIFY(tested.wait(NetworkWaitMs));
        QCOMPARE(tested.takeFirst().first().toBool(), true);
        QCOMPARE(rig->server.refreshes, 2);
    }

    void revokedAccessFailsAndAsksToConnectAgain()
    {
        QVERIFY(rig->connectAccount());
        rig->enableDrive();
        rig->server.revoked.append(rig->server.refreshToken);
        rig->clock.advance(DriveAuth::DefaultLifetimeMs);
        QSignalSpy failed(rig->controller.get(), &CloudUploadController::uploadFailed);
        QVERIFY(!enqueue(QStringLiteral("Gravação 5.mp4"), 1000).isEmpty());

        QVERIFY(failed.wait(NetworkWaitMs));
        QCOMPARE(rig->onlyJob().state, UploadJob::State::Failed);
        QCOMPARE(rig->onlyJob().error, QStringLiteral("O Google não aceita mais o acesso do Take. Conecte a conta de novo."));
        QCOMPARE(rig->server.requestsTo(QStringLiteral("/upload/")).size(), 0);
        QVERIFY(!rig->account()->isConnected());
        QVERIFY(rig->secrets.read(DriveAuth::refreshTokenKey()).isEmpty());
    }

    void aDifferentMd5IsNotConfirmed()
    {
        QVERIFY(rig->connectAccount());
        rig->enableDrive();
        rig->server.corruptMd5 = true;
        QVERIFY(!enqueue(QStringLiteral("Gravação 6.mp4"), ChunkSize / 2).isEmpty());

        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Failed, NetworkWaitMs);
        QVERIFY(rig->onlyJob().error.contains(u"não confere"));
        QTRY_VERIFY_WITH_TIMEOUT(rig->server.filesIn(rig->folderId).isEmpty(), NetworkWaitMs); // a cópia errada foi apagada
    }

    void uploadsAnEmptyFile()
    {
        QVERIFY(rig->connectAccount());
        rig->enableDrive();
        QVERIFY(!enqueue(QStringLiteral("Vazio.mp4"), 0).isEmpty());
        QTRY_COMPARE_WITH_TIMEOUT(rig->onlyJob().state, UploadJob::State::Uploaded, NetworkWaitMs);
        QCOMPARE(rig->server.filesIn(rig->folderId).size(), 1);
    }

    void createsAndListsFolders()
    {
        QVERIFY(rig->connectAccount());
        QSignalSpy done(this, &QObject::objectNameChanged);
        DriveFolder created;
        rig->controller->driveFolders()->create(QStringLiteral("Gravações"), [&](const DriveFolder &folder, const CloudResult &result) {
            QVERIFY(result.ok());
            created = folder;
            setObjectName(QStringLiteral("criada"));
        });
        QVERIFY(done.wait(NetworkWaitMs));
        QCOMPARE(created.name, QStringLiteral("Gravações"));

        QList<DriveFolder> listed;
        rig->controller->driveFolders()->list([&](const QList<DriveFolder> &folders, const CloudResult &result) {
            QVERIFY(result.ok());
            listed = folders;
            setObjectName(QStringLiteral("listadas"));
        });
        QVERIFY(done.wait(NetworkWaitMs));
        QCOMPARE(listed.size(), 2);
        QVERIFY(listed.contains(created));
        const QUrlQuery query(rig->server.requests.constLast().query);
        QVERIFY(query.queryItemValue(QStringLiteral("q"), QUrl::FullyDecoded).contains(u"application/vnd.google-apps.folder"));
    }

    void testConnectionReportsAMissingFolder()
    {
        QVERIFY(rig->connectAccount());
        rig->enableDrive();
        rig->server.files.remove(rig->folderId);
        QSignalSpy tested(rig->controller.get(), &CloudUploadController::connectionTested);
        rig->controller->testConnection();
        QVERIFY(tested.wait(NetworkWaitMs));
        QCOMPARE(tested.first().at(0).toBool(), false);
        QVERIFY(tested.first().at(1).toString().contains(u"pasta"));
    }

    void disconnectForgetsTheTokenAndRevokesIt()
    {
        QVERIFY(rig->connectAccount());
        QSignalSpy changed(rig->account(), &DriveAuth::connectedChanged);
        rig->account()->disconnectAccount();
        QCOMPARE(changed.size(), 1);
        QVERIFY(!rig->account()->isConnected());
        QVERIFY(rig->secrets.read(DriveAuth::refreshTokenKey()).isEmpty());
        QTRY_COMPARE_WITH_TIMEOUT(rig->server.revoked, QStringList {rig->server.refreshToken}, NetworkWaitMs);

        rig->enableDrive();
        QSignalSpy tested(rig->controller.get(), &CloudUploadController::connectionTested);
        rig->controller->testConnection();
        QVERIFY(tested.wait(NetworkWaitMs));
        QCOMPARE(tested.first().at(0).toBool(), false);
    }

    void withoutAClientIdTheDriveIsUnavailable()
    {
        rig->createController(GoogleAppCredentials {});
        QVERIFY(!rig->account()->isAvailable());
        QCOMPARE(rig->account()->problem(), QStringLiteral("Falta configurar o client ID do Google nesta versão do Take."));

        QSignalSpy failed(rig->account(), &DriveAuth::connectFailed);
        rig->account()->connectAccount();
        QCOMPARE(failed.size(), 1);
        QVERIFY(rig->browserOpened.isEmpty());

        rig->enableDrive();
        QSignalSpy tested(rig->controller.get(), &CloudUploadController::connectionTested);
        rig->controller->testConnection();
        QVERIFY(tested.wait(NetworkWaitMs));
        QCOMPARE(tested.first().at(1).toString(), rig->account()->problem());
        QVERIFY(rig->server.requests.isEmpty());
    }

    void theEnvironmentClientIdWinsOverTheBuild()
    {
        qputenv("TAKE_GOOGLE_CLIENT_ID", "do-ambiente.apps.googleusercontent.com");
        qputenv("TAKE_GOOGLE_CLIENT_SECRET", "segredo-do-ambiente");
        const GoogleAppCredentials app = GoogleAppCredentials::fromBuild();
        qunsetenv("TAKE_GOOGLE_CLIENT_ID");
        qunsetenv("TAKE_GOOGLE_CLIENT_SECRET");
        QCOMPARE(app.clientId, QStringLiteral("do-ambiente.apps.googleusercontent.com"));
        QCOMPARE(app.clientSecret, QStringLiteral("segredo-do-ambiente"));
        QVERIFY(app.problem().isEmpty());
    }

    void driveFolderIsSavedPerComputer()
    {
        rig->enableDrive();
        rig->controller.reset();
        rig->createController();
        QCOMPARE(rig->controller->settings().drive.folderId, rig->folderId);
        QCOMPARE(rig->controller->settings().drive.folderName, QStringLiteral("Take"));
        QCOMPARE(rig->controller->settings().destinationId, QStringLiteral("drive"));
    }
};

QTEST_GUILESS_MAIN(TestDriveUpload)
#include "tst_driveupload.moc"
