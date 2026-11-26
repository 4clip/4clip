#include "InstalledPluginsFixture.h"
#include "PluginPackage.h"
#include "PluginStoreController.h"
#include "StoreListing.h"
#include "TrustedPluginKeys.h"

#include <QCryptographicHash>
#include <QDir>
#include <QHttpServer>
#include <QHttpServerRequest>
#include <QHttpServerResponse>
#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTemporaryDir>

using namespace plugintest;
using namespace fourclip::plugin::packages;

namespace {

QString sha256Hex(const QByteArray &data)
{
    return QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
}

} // namespace

// Loja de plugins (App.pluginStore) contra uma loja falsa em 127.0.0.1: não configurada,
// indisponível, catálogo mesclado com o instalado, instalar e atualizar da loja, sha256 errado
// e assinatura obrigatória mesmo com a opção de desenvolvedor.
class TestPluginStore : public QObject
{
    Q_OBJECT

private:
    QHttpServer m_server;
    QTcpServer *m_tcp = nullptr;
    QByteArray m_package;           // o que /packages/exemplo.fourclipplugin entrega
    QJsonObject m_release;          // "latest" do exemplo no catálogo
    QJsonArray m_recalled;
    QByteArray m_lastLanguage;      // Accept-Language do último pedido do catálogo
    std::unique_ptr<Fixture> f;
    std::unique_ptr<QNetworkAccessManager> m_network;
    std::unique_ptr<PluginStoreController> m_store;
    QTemporaryDir m_downloads;

    QString base() const { return QStringLiteral("http://127.0.0.1:%1/").arg(m_tcp->serverPort()); }

    QJsonObject catalog() const
    {
        const QJsonObject plugin{{QStringLiteral("id"), ExemploId},
                                 {QStringLiteral("name"), QStringLiteral("Exemplo externo")},
                                 {QStringLiteral("summary"), QStringLiteral("Contador de exemplo.")},
                                 {QStringLiteral("publisher"), QStringLiteral("4clip")},
                                 {QStringLiteral("latest"), m_release},
                                 {QStringLiteral("recalled"), m_recalled}};
        return {{QStringLiteral("generatedAt"), QStringLiteral("2026-11-18T12:00:00Z")},
                {QStringLiteral("plugins"), QJsonArray{plugin}}};
    }

    QJsonObject details() const
    {
        return {{QStringLiteral("id"), ExemploId},
                {QStringLiteral("name"), QStringLiteral("Exemplo externo")},
                {QStringLiteral("description"), QStringLiteral("Um plugin de exemplo.")},
                {QStringLiteral("permissions"),
                 QJsonArray{QJsonObject{{QStringLiteral("permission"), QStringLiteral("network:exemplo.app")},
                                        {QStringLiteral("reason"), QStringLiteral("Buscar contagens.")}}}}};
    }

    // Publica `bytes` como a última versão; a assinatura do catálogo é a da loja sobre o hash.
    void publish(const QString &version, const QByteArray &bytes, const std::optional<TestKey> &signer)
    {
        m_package = bytes;
        const QString path = f->writePackage(QStringLiteral("publicado.fourclipplugin"), bytes);
        const PluginPackage package = PluginPackage::open(path, f->controller->installation().verifier());
        const QByteArray signature = signer ? signer->signer().sign(package.digest()) : QByteArrayLiteral("x");
        m_release = {{QStringLiteral("version"), version},
                     {QStringLiteral("apiMin"), plugin::ApiVersion},
                     {QStringLiteral("apiMax"), plugin::ApiVersion},
                     {QStringLiteral("size"), bytes.size()},
                     {QStringLiteral("sha256"), sha256Hex(bytes)},
                     {QStringLiteral("url"), QStringLiteral("/packages/exemplo.fourclipplugin")},
                     {QStringLiteral("signature"), QString::fromLatin1(signature.toBase64())}};
    }

    void openStore()
    {
        m_store->setUrl(base());
        QTRY_COMPARE_WITH_TIMEOUT(m_store->status(), QStringLiteral("ready"), WaitMs);
    }

    QString listedState() const
    {
        return m_store->plugins().value(0).toMap().value(QStringLiteral("state")).toString();
    }

    QStringList leftoverDownloads() const { return QDir(m_downloads.path()).entryList(QDir::Files); }

private slots:
    void initTestCase()
    {
        m_server.route(QStringLiteral("/api/v1/catalog"), [this](const QHttpServerRequest &request) {
            m_lastLanguage = request.value("Accept-Language");
            return QHttpServerResponse(catalog());
        });
        m_server.route(QStringLiteral("/api/v1/plugins/<arg>"), [this](const QString &) {
            return QHttpServerResponse(details());
        });
        m_server.route(QStringLiteral("/packages/exemplo.fourclipplugin"), [this] {
            return QHttpServerResponse(QByteArrayLiteral("application/octet-stream"), m_package);
        });
        m_tcp = new QTcpServer(this);
        QVERIFY(m_tcp->listen(QHostAddress::LocalHost));
        QVERIFY(m_server.bind(m_tcp));
    }

    void init()
    {
        f = std::make_unique<Fixture>();
        m_network = std::make_unique<QNetworkAccessManager>();
        m_store = std::make_unique<PluginStoreController>(PluginStoreController::Dependencies{
            f->settings.get(), m_network.get(), f->controller.get(), QStringLiteral("1.0.0"),
            PluginPlatform::current(), m_downloads.path(), {}, {}});
        m_recalled = {};
        publish(QStringLiteral("1.0.0"), exemploPackage(QStringLiteral("1.0.0"), f->key), f->key);
    }

    void cleanup()
    {
        m_store.reset();
        m_network.reset();
        f.reset();
        const QStringList leftover = leftoverDownloads();
        QVERIFY2(leftover.isEmpty(), qPrintable(leftover.join(QLatin1Char(' '))));
    }

    void storeIsNotConfiguredByDefault()
    {
        QCOMPARE(m_store->url(), QString());
        QCOMPARE(m_store->status(), QStringLiteral("notConfigured"));
        m_store->refresh();
        QCOMPARE(m_store->status(), QStringLiteral("notConfigured"));
        QVERIFY(m_store->plugins().isEmpty());
    }

    // A loja oficial vale sem configurar nada; apagar o endereço desliga a loja de vez.
    void officialStoreIsUsedUntilTheOperatorChangesIt()
    {
        const auto official = [this] {
            return std::make_unique<PluginStoreController>(PluginStoreController::Dependencies{
                f->settings.get(), m_network.get(), f->controller.get(), QStringLiteral("1.0.0"),
                PluginPlatform::current(), m_downloads.path(), {}, base()});
        };
        auto store = official();
        QCOMPARE(store->url(), base());
        store->refresh();
        QTRY_COMPARE_WITH_TIMEOUT(store->status(), QStringLiteral("ready"), WaitMs);
        QCOMPARE(store->plugins().size(), 1);

        store->setUrl(QString());
        QCOMPARE(store->status(), QStringLiteral("notConfigured"));
        QCOMPARE(official()->url(), QString());
    }

    // A chave pública da loja oficial vem no 4clip, sem depender da configuração.
    void officialStoreKeyIsEmbedded()
    {
        QTemporaryDir dir;
        QSettings empty(dir.filePath(QStringLiteral("vazio.ini")), QSettings::IniFormat);
        const auto key = TrustedPluginKeys::load(empty).publicKey(QStringLiteral("loja-2026-11"));
        QVERIFY(key.has_value());
        QCOMPARE(key->toBase64(), QByteArrayLiteral("SwNABTiBhAtW786e6hKRLHk3gXbQqWRSRxqrd7vKxvg="));
    }

    void storeDownIsUnavailableWithAReason()
    {
        QTcpServer closed;
        QVERIFY(closed.listen(QHostAddress::LocalHost));
        const quint16 port = closed.serverPort();
        closed.close();
        m_store->setUrl(QStringLiteral("http://127.0.0.1:%1/").arg(port));
        QTRY_COMPARE_WITH_TIMEOUT(m_store->status(), QStringLiteral("unavailable"), WaitMs);
        QVERIFY(!m_store->unavailableReason().isEmpty());
    }

    void urlIsRemembered()
    {
        openStore();
        PluginStoreController again({f->settings.get(), m_network.get(), f->controller.get(), QStringLiteral("1.0.0"),
                                     PluginPlatform::current(), {}, {}, {}});
        QCOMPARE(again.url(), base());
    }

    // O idioma do 4clip vai desde o primeiro pedido, sem esperar o operador trocar de idioma.
    void languageIsSentFromTheStart()
    {
        PluginStoreController english({f->settings.get(), m_network.get(), f->controller.get(), QStringLiteral("1.0.0"),
                                       PluginPlatform::current(), m_downloads.path(), QStringLiteral("en_US"), {}});
        english.setUrl(base());
        QTRY_COMPARE_WITH_TIMEOUT(english.status(), QStringLiteral("ready"), WaitMs);
        QCOMPARE(m_lastLanguage, QByteArrayLiteral("en-US"));
    }

    void catalogIsMergedWithWhatIsInstalled()
    {
        openStore();
        QCOMPARE(listedState(), QStringLiteral("available"));
        QVERIFY(f->installFile(QUrl::fromLocalFile(
            f->writePackage(QStringLiteral("v1.fourclipplugin"), exemploPackage(QStringLiteral("1.0.0"), f->key)))));
        QCOMPARE(listedState(), QStringLiteral("installed"));

        publish(QStringLiteral("1.1.0"), exemploPackage(QStringLiteral("1.1.0"), f->key), f->key);
        m_store->refresh();
        QTRY_COMPARE_WITH_TIMEOUT(listedState(), QStringLiteral("update"), WaitMs);

        m_recalled = {QStringLiteral("1.0.0")};
        m_store->refresh();
        QTRY_COMPARE_WITH_TIMEOUT(listedState(), QStringLiteral("recalled"), WaitMs);
    }

    void incompatibleVersionIsMarkedAndNotInstalled()
    {
        m_release.insert(QStringLiteral("apiMin"), plugin::ApiVersion + 1);
        m_release.insert(QStringLiteral("apiMax"), plugin::ApiVersion + 1);
        openStore();
        QCOMPARE(listedState(), QStringLiteral("incompatible"));
        QVERIFY(!m_store->install(ExemploId));
    }

    void installsFromTheStore()
    {
        openStore();
        QSignalSpy failed(m_store.get(), &PluginStoreController::failed);
        QVERIFY(m_store->install(ExemploId));
        QTRY_COMPARE_WITH_TIMEOUT(f->controller->installedVersion(ExemploId), QStringLiteral("1.0.0"), WaitMs);
        QCOMPARE(failed.count(), 0);
        QVERIFY(m_store->downloads().isEmpty());
        QCOMPARE(listedState(), QStringLiteral("installed"));
        QVERIFY(f->registry->isActive(ExemploId));
    }

    void updatesFromTheStoreOnlyOffAir()
    {
        openStore();
        QVERIFY(m_store->install(ExemploId));
        QTRY_COMPARE_WITH_TIMEOUT(f->controller->installedVersion(ExemploId), QStringLiteral("1.0.0"), WaitMs);
        f->onAir = {1};
        publish(QStringLiteral("1.1.0"), exemploPackage(QStringLiteral("1.1.0"), f->key), f->key);
        m_store->refresh();
        QTRY_COMPARE_WITH_TIMEOUT(listedState(), QStringLiteral("update"), WaitMs);
        QVERIFY(m_store->install(ExemploId));
        QTRY_COMPARE_WITH_TIMEOUT(f->described(ExemploId).value(QStringLiteral("pendingVersion")).toString(),
                                  QStringLiteral("1.1.0"), WaitMs);
        QCOMPARE(f->controller->installedVersion(ExemploId), QStringLiteral("1.0.0"));
        QCOMPARE(listedState(), QStringLiteral("pending")); // baixar de novo daria erro
        f->onAir.clear();
        f->controller->applyPendingVersions();
        QCOMPARE(f->controller->installedVersion(ExemploId), QStringLiteral("1.1.0"));
    }

    // A 1.1 pede uma permissão que a 1.0 não tinha: não entra sozinha, o operador confere.
    void updateAskingNewPermissionsWaitsForConfirmation()
    {
        openStore();
        QVERIFY(m_store->install(ExemploId));
        QTRY_COMPARE_WITH_TIMEOUT(f->controller->installedVersion(ExemploId), QStringLiteral("1.0.0"), WaitMs);
        publish(QStringLiteral("1.1.0"), exemploPackage(QStringLiteral("1.1.0"), f->key, {QStringLiteral("secrets")}),
                f->key);
        m_store->refresh();
        QTRY_COMPARE_WITH_TIMEOUT(listedState(), QStringLiteral("update"), WaitMs);
        QSignalSpy confirm(m_store.get(), &PluginStoreController::confirmationNeeded);
        QVERIFY(m_store->install(ExemploId));
        QTRY_COMPARE_WITH_TIMEOUT(confirm.count(), 1, WaitMs);
        QCOMPARE(f->controller->installedVersion(ExemploId), QStringLiteral("1.0.0"));
        QVERIFY(f->described(ExemploId).value(QStringLiteral("pendingVersion")).toString().isEmpty());

        // O diálogo instala o arquivo que mostrou.
        QVERIFY(f->installFile(confirm.constFirst().constFirst().toUrl()));
        QCOMPARE(f->controller->installedVersion(ExemploId), QStringLiteral("1.1.0"));
    }

    // Trocar o endereço da loja cancela os downloads da loja antiga.
    void changingTheStoreCancelsDownloads()
    {
        openStore();
        QSignalSpy failed(m_store.get(), &PluginStoreController::failed);
        QVERIFY(m_store->install(ExemploId));
        m_store->setUrl(QString());
        QVERIFY(m_store->downloads().isEmpty());
        QTest::qWait(300);
        QVERIFY(f->controller->installedVersion(ExemploId).isEmpty());
        QCOMPARE(failed.count(), 0);
    }

    void wrongSha256IsRefused()
    {
        m_release.insert(QStringLiteral("sha256"), QString(64, QLatin1Char('0')));
        openStore();
        QSignalSpy failed(m_store.get(), &PluginStoreController::failed);
        QVERIFY(m_store->install(ExemploId));
        QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, WaitMs);
        QVERIFY(f->controller->installedVersion(ExemploId).isEmpty());
        QVERIFY(m_store->downloads().isEmpty());
    }

    void unsignedPackageFromTheStoreIsRefusedEvenForDevelopers()
    {
        f->controller->setAllowUnsigned(true);
        publish(QStringLiteral("1.0.0"), exemploPackage(QStringLiteral("1.0.0")), std::nullopt);
        openStore();
        QSignalSpy failed(m_store.get(), &PluginStoreController::failed);
        QVERIFY(m_store->install(ExemploId));
        QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, WaitMs);
        QVERIFY(f->controller->installedVersion(ExemploId).isEmpty());
    }

    void catalogSignatureMustMatchThePackage()
    {
        // O pacote é assinado, mas o catálogo traz a assinatura de outro conteúdo.
        const TestKey other = TestKey::generate(QStringLiteral("outra"));
        publish(QStringLiteral("1.0.0"), exemploPackage(QStringLiteral("1.0.0"), f->key), other);
        openStore();
        QSignalSpy failed(m_store.get(), &PluginStoreController::failed);
        QVERIFY(m_store->install(ExemploId));
        QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, WaitMs);
        QVERIFY(f->controller->installedVersion(ExemploId).isEmpty());
    }

    void unknownPluginIsNotInstalled()
    {
        openStore();
        QSignalSpy failed(m_store.get(), &PluginStoreController::failed);
        QVERIFY(!m_store->install(QStringLiteral("io.fourclip.outro")));
        QCOMPARE(failed.count(), 1);
    }

    void detailsCarryPermissionsInPlainLanguage()
    {
        openStore();
        m_store->loadDetails(ExemploId);
        QTRY_COMPARE_WITH_TIMEOUT(m_store->details().value(QStringLiteral("name")).toString(),
                                  QStringLiteral("Exemplo externo"), WaitMs);
        const QVariantMap permission = m_store->details().value(QStringLiteral("permissions")).toList().value(0).toMap();
        QCOMPARE(permission.value(QStringLiteral("text")).toString(), QStringLiteral("Internet: só exemplo.app"));
        QCOMPARE(permission.value(QStringLiteral("reason")).toString(), QStringLiteral("Buscar contagens."));
    }

    void stateRules()
    {
        store::StoreCatalogEntry entry;
        entry.latest.version = QStringLiteral("1.2.0");
        entry.latest.apiMin = entry.latest.apiMax = plugin::ApiVersion;
        entry.recalled = {QStringLiteral("1.1.0")};
        using StoreListing::State;
        QCOMPARE(StoreListing::stateOf(entry, {}), State::Available);
        QCOMPARE(StoreListing::stateOf(entry, QStringLiteral("1.2.0")), State::Installed);
        QCOMPARE(StoreListing::stateOf(entry, QStringLiteral("1.3.0")), State::Installed);
        QCOMPARE(StoreListing::stateOf(entry, QStringLiteral("1.0.0")), State::Update);
        // A atualização já baixada espera o plugin sair do ar: não oferece baixar de novo.
        QCOMPARE(StoreListing::stateOf(entry, QStringLiteral("1.0.0"), QStringLiteral("1.2.0")), State::Pending);
        QCOMPARE(StoreListing::stateOf(entry, QStringLiteral("1.1.0")), State::Recalled);
        entry.latest.apiMin = plugin::ApiVersion + 1;
        entry.latest.apiMax = plugin::ApiVersion + 1;
        QCOMPARE(StoreListing::stateOf(entry, {}), State::Incompatible);
        QCOMPARE(StoreListing::stateOf(entry, QStringLiteral("1.0.0")), State::Installed);
    }
};

QTEST_MAIN(TestPluginStore)
#include "tst_pluginstore.moc"
