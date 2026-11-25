#include "PluginStoreClient.h"

#include <QCryptographicHash>
#include <QDir>
#include <QHttpServer>
#include <QHttpServerRequest>
#include <QHttpServerResponse>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QUrlQuery>
#include <QtTest>

using namespace fourclip::store;

namespace {

using Status = PluginStoreClient::Status;

// Conta os pedidos que de fato saem, para provar que um endereço recusado nem é pedido.
class CountingNetwork : public QNetworkAccessManager
{
public:
    int requests = 0;

protected:
    QNetworkReply *createRequest(Operation op, const QNetworkRequest &request, QIODevice *data) override
    {
        ++requests;
        return QNetworkAccessManager::createRequest(op, request, data);
    }
};

QByteArray sha256Hex(const QByteArray &data)
{
    return QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex();
}

QJsonObject releaseJson(const QByteArray &package)
{
    return {{QStringLiteral("version"), QStringLiteral("1.0.0")},
            {QStringLiteral("apiMin"), 1},
            {QStringLiteral("apiMax"), 1},
            {QStringLiteral("size"), package.size()},
            {QStringLiteral("sha256"), QString::fromLatin1(sha256Hex(package))},
            {QStringLiteral("url"), QStringLiteral("/packages/exemplo.fourclipplugin")},
            {QStringLiteral("signature"), QStringLiteral("c2lnbmF0dXJl")}};
}

QJsonObject pluginJson(const QByteArray &package)
{
    return {{QStringLiteral("id"), QStringLiteral("io.fourclip.exemplo")},
            {QStringLiteral("name"), QStringLiteral("Exemplo")},
            {QStringLiteral("latest"), releaseJson(package)}};
}

QHttpServerResponse json(const QJsonObject &object)
{
    return QHttpServerResponse(object);
}

StoreRelease release(const QByteArray &body, const QString &url = QStringLiteral("/packages/exemplo.fourclipplugin"))
{
    StoreRelease r;
    r.version = QStringLiteral("1.0.0");
    r.size = body.size();
    r.sha256 = QString::fromLatin1(sha256Hex(body));
    r.url = QUrl(url);
    return r;
}

} // namespace

class TestStoreClient : public QObject
{
    Q_OBJECT

private:
    QHttpServer m_server;
    QTcpServer *m_tcp = nullptr;
    QByteArray m_package = QByteArray(200 * 1024, 'p');
    QByteArray m_served;          // o que o servidor manda como pacote
    QByteArray m_catalogBody;     // vazio = catálogo bom
    int m_catalogStatus = 200;
    QUrlQuery m_lastCatalogQuery;
    QByteArray m_lastLanguage;
    int m_packageRequests = 0;
    CountingNetwork *m_network = nullptr;
    PluginStoreClient *m_client = nullptr;
    QTemporaryDir m_downloads;

    QUrl base() const { return QUrl(QStringLiteral("http://127.0.0.1:%1/").arg(m_tcp->serverPort())); }

    QHttpServerResponse catalogResponse(const QHttpServerRequest &request)
    {
        m_lastCatalogQuery = request.query();
        if (m_catalogStatus != 200)
            return QHttpServerResponse(QHttpServerResponse::StatusCode(m_catalogStatus));
        if (!m_catalogBody.isEmpty())
            return QHttpServerResponse(QByteArrayLiteral("application/json"), m_catalogBody);
        const QJsonObject root{{QStringLiteral("generatedAt"), QStringLiteral("2026-11-18T12:00:00Z")},
                               {QStringLiteral("plugins"), QJsonArray{pluginJson(m_package)}}};
        return json(root);
    }

    QHttpServerResponse detailsResponse(const QString &id, const QHttpServerRequest &request)
    {
        m_lastLanguage = request.value("Accept-Language");
        if (id != QLatin1String("io.fourclip.exemplo") && id != QLatin1String("io.fourclip.trocado"))
            return QHttpServerResponse(QHttpServerResponse::StatusCode::NotFound);
        QJsonObject o = pluginJson(m_package);
        o.insert(QStringLiteral("description"), QStringLiteral("Um plugin de exemplo."));
        o.insert(QStringLiteral("permissions"),
                 QJsonArray{QJsonObject{{QStringLiteral("permission"), QStringLiteral("storage")},
                                        {QStringLiteral("reason"), QStringLiteral("Guardar os quadros.")}}});
        return json(o);
    }

    void startServer()
    {
        m_server.route(QStringLiteral("/api/v1/catalog"), [this](const QHttpServerRequest &request) {
            return catalogResponse(request);
        });
        m_server.route(QStringLiteral("/api/v1/plugins/<arg>"),
                       [this](const QString &id, const QHttpServerRequest &request) { return detailsResponse(id, request); });
        m_server.route(QStringLiteral("/packages/exemplo.fourclipplugin"), [this] {
            ++m_packageRequests;
            return QHttpServerResponse(QByteArrayLiteral("application/octet-stream"), m_served);
        });
        m_server.route(QStringLiteral("/packages/redireciona.fourclipplugin"), [] {
            QHttpServerResponse response(QHttpServerResponse::StatusCode::Found);
            QHttpHeaders headers;
            headers.append(QHttpHeaders::WellKnownHeader::Location, "http://example.com/exemplo.fourclipplugin");
            response.setHeaders(std::move(headers));
            return response;
        });
        m_tcp = new QTcpServer(this);
        QVERIFY(m_tcp->listen(QHostAddress::LocalHost));
        QVERIFY(m_server.bind(m_tcp));
    }

    void waitStatus(Status status)
    {
        QTRY_COMPARE_WITH_TIMEOUT(m_client->status(), status, 10000);
    }

    QStringList leftoverDownloads() const
    {
        return QDir(m_downloads.path()).entryList(QDir::Files);
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_downloads.isValid());
        startServer();
    }

    void init()
    {
        m_served = m_package;
        m_catalogBody.clear();
        m_catalogStatus = 200;
        m_packageRequests = 0;
        m_network = new CountingNetwork;
        m_client = new PluginStoreClient(m_network, m_network);
        m_client->setDownloadDirectory(m_downloads.path());
        StoreQuery query;
        query.fourclipVersion = QStringLiteral("1.4.0");
        query.platform = QStringLiteral("macos-arm64");
        query.language = QStringLiteral("pt-BR");
        m_client->setQuery(query);
        m_client->setBaseUrl(base());
    }

    void cleanup()
    {
        delete m_network;
        QDir(m_downloads.path()).removeRecursively();
        QDir().mkpath(m_downloads.path());
    }

    void catalogLoads()
    {
        QSignalSpy loaded(m_client, &PluginStoreClient::catalogLoaded);
        QCOMPARE(m_client->status(), Status::Idle);
        m_client->fetchCatalog();
        QCOMPARE(m_client->status(), Status::Loading);
        waitStatus(Status::Ready);
        QCOMPARE(loaded.size(), 1);
        const auto catalog = loaded.first().first().value<StoreCatalog>();
        QCOMPARE(catalog.plugins.size(), 1);
        QCOMPARE(catalog.plugins.first().id, QStringLiteral("io.fourclip.exemplo"));
        QCOMPARE(m_lastCatalogQuery.queryItemValue(QStringLiteral("fourclip")), QStringLiteral("1.4.0"));
        QCOMPARE(m_lastCatalogQuery.queryItemValue(QStringLiteral("platform")), QStringLiteral("macos-arm64"));
        QCOMPARE(m_lastCatalogQuery.queryItemValue(QStringLiteral("channel")), QStringLiteral("stable"));
        QVERIFY(m_client->unavailableReason().isEmpty());
    }

    void invalidJsonMakesStoreUnavailable()
    {
        m_catalogBody = QByteArrayLiteral("{ isto não é json");
        m_client->fetchCatalog();
        waitStatus(Status::Unavailable);
        QCOMPARE(m_client->unavailableReason(), QStringLiteral("A loja respondeu com dados inválidos."));
    }

    void serverErrorMakesStoreUnavailable()
    {
        m_catalogStatus = 503;
        m_client->fetchCatalog();
        waitStatus(Status::Unavailable);
        QVERIFY(m_client->unavailableReason().contains(QLatin1String("HTTP 503")));
    }

    void closedPortMakesStoreUnavailable()
    {
        QTcpServer closed;
        QVERIFY(closed.listen(QHostAddress::LocalHost));
        const quint16 port = closed.serverPort();
        closed.close();
        m_client->setBaseUrl(QUrl(QStringLiteral("http://127.0.0.1:%1").arg(port)));
        m_client->fetchCatalog();
        waitStatus(Status::Unavailable);
        QVERIFY(m_client->unavailableReason().startsWith(QStringLiteral("Sem conexão com a loja")));
    }

    void emptyAddressIsNotConfigured()
    {
        m_client->setBaseUrl(QUrl());
        QCOMPARE(m_client->status(), Status::NotConfigured);
        m_client->fetchCatalog();
        QCOMPARE(m_client->status(), Status::NotConfigured);
        QCOMPARE(m_client->unavailableReason(), QStringLiteral("Loja não configurada."));
        QCOMPARE(m_network->requests, 0);
    }

    void plainHttpStoreIsRefused()
    {
        m_client->setBaseUrl(QUrl(QStringLiteral("http://loja.example")));
        m_client->fetchCatalog();
        QCOMPARE(m_client->status(), Status::Unavailable);
        QCOMPARE(m_network->requests, 0);
    }

    void detailsLoad()
    {
        QSignalSpy loaded(m_client, &PluginStoreClient::detailsLoaded);
        m_client->fetchDetails(QStringLiteral("io.fourclip.exemplo"));
        QTRY_COMPARE_WITH_TIMEOUT(loaded.size(), 1, 10000);
        const auto details = loaded.first().first().value<StorePluginDetails>();
        QCOMPARE(details.description, QStringLiteral("Um plugin de exemplo."));
        QCOMPARE(details.permissions.size(), 1);
        QVERIFY(details.latest.has_value());
        QCOMPARE(m_lastLanguage, QByteArrayLiteral("pt-BR"));
    }

    void detailsFailures_data()
    {
        QTest::addColumn<QString>("id");
        QTest::addColumn<int>("requests");
        QTest::newRow("não existe") << QStringLiteral("io.fourclip.nenhum") << 1;
        QTest::newRow("id de outro plugin") << QStringLiteral("io.fourclip.trocado") << 1;
        QTest::newRow("id inválido") << QStringLiteral("../segredo") << 0;
    }

    void detailsFailures()
    {
        QFETCH(QString, id);
        QFETCH(int, requests);
        QSignalSpy failed(m_client, &PluginStoreClient::detailsFailed);
        m_client->fetchDetails(id);
        QTRY_COMPARE_WITH_TIMEOUT(failed.size(), 1, 10000);
        QCOMPARE(failed.first().first().toString(), id);
        QVERIFY(!failed.first().last().toString().isEmpty());
        QCOMPARE(m_network->requests, requests);
    }

    void downloadDeliversVerifiedFile()
    {
        QSignalSpy finished(m_client, &PluginStoreClient::downloadFinished);
        QSignalSpy progress(m_client, &PluginStoreClient::downloadProgress);
        m_client->downloadPackage(QStringLiteral("io.fourclip.exemplo"), release(m_package));
        QTRY_COMPARE_WITH_TIMEOUT(finished.size(), 1, 10000);
        const QString path = finished.first().last().toString();
        QVERIFY(path.startsWith(m_downloads.path()));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), m_package);
        QVERIFY(!progress.isEmpty());
        QCOMPARE(progress.last().at(1).toLongLong(), m_package.size());
    }

    void downloadWithWrongHashIsDiscarded()
    {
        m_served = m_package;
        m_served[10] = 'x';
        QSignalSpy failed(m_client, &PluginStoreClient::downloadFailed);
        m_client->downloadPackage(QStringLiteral("io.fourclip.exemplo"), release(m_package));
        QTRY_COMPARE_WITH_TIMEOUT(failed.size(), 1, 10000);
        QVERIFY(failed.first().last().toString().contains(QLatin1String("sha256")));
        QTRY_VERIFY(leftoverDownloads().isEmpty());
    }

    void downloadLargerThanDeclaredIsStopped()
    {
        m_served = m_package + QByteArray(4096, 'a');
        QSignalSpy failed(m_client, &PluginStoreClient::downloadFailed);
        m_client->downloadPackage(QStringLiteral("io.fourclip.exemplo"), release(m_package));
        QTRY_COMPARE_WITH_TIMEOUT(failed.size(), 1, 10000);
        QCOMPARE(failed.first().last().toString(),
                 QStringLiteral("O pacote é maior que o tamanho informado pela loja."));
        QTRY_VERIFY(leftoverDownloads().isEmpty());
    }

    void downloadAboveTheCeilingIsRefused()
    {
        StoreRelease huge = release(m_package);
        huge.size = MaxPackageSize + 1;
        QSignalSpy failed(m_client, &PluginStoreClient::downloadFailed);
        m_client->downloadPackage(QStringLiteral("io.fourclip.exemplo"), huge);
        QCOMPARE(failed.size(), 1);
        QCOMPARE(m_network->requests, 0);
    }

    void externalHttpPackageIsRefusedWithoutRequest()
    {
        QSignalSpy failed(m_client, &PluginStoreClient::downloadFailed);
        m_client->downloadPackage(QStringLiteral("io.fourclip.exemplo"),
                                  release(m_package, QStringLiteral("http://example.com/exemplo.fourclipplugin")));
        QCOMPARE(failed.size(), 1);
        QCOMPARE(m_network->requests, 0);
        QCOMPARE(m_packageRequests, 0);
    }

    void redirectToExternalHttpIsRefused()
    {
        QSignalSpy failed(m_client, &PluginStoreClient::downloadFailed);
        m_client->downloadPackage(QStringLiteral("io.fourclip.exemplo"),
                                  release(m_package, QStringLiteral("/packages/redireciona.fourclipplugin")));
        QTRY_COMPARE_WITH_TIMEOUT(failed.size(), 1, 10000);
        QVERIFY(failed.first().last().toString().contains(QLatin1String("https")));
        QCOMPARE(m_network->requests, 1);
    }

    void cancelledDownloadLeavesNothing()
    {
        QSignalSpy finished(m_client, &PluginStoreClient::downloadFinished);
        QSignalSpy failed(m_client, &PluginStoreClient::downloadFailed);
        m_client->downloadPackage(QStringLiteral("io.fourclip.exemplo"), release(m_package));
        m_client->cancelDownload(QStringLiteral("io.fourclip.exemplo"));
        QTest::qWait(200);
        QVERIFY(finished.isEmpty());
        QVERIFY(failed.isEmpty());
        QVERIFY(leftoverDownloads().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestStoreClient)
#include "tst_store_client.moc"
