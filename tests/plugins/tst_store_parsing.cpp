#include "StoreCatalog.h"
#include "StoreEndpoints.h"
#include "StorePluginDetails.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrlQuery>
#include <QtTest>

using namespace fourclip::store;

namespace {

QJsonObject release(const QString &version = QStringLiteral("1.0.0"))
{
    return {{QStringLiteral("version"), version},
            {QStringLiteral("apiMin"), 1},
            {QStringLiteral("apiMax"), 1},
            {QStringLiteral("size"), 2400000},
            {QStringLiteral("sha256"), QString(64, QLatin1Char('A'))},
            {QStringLiteral("url"), QStringLiteral("/packages/meuhinario-1.0.0.fourclipplugin")},
            {QStringLiteral("signature"), QStringLiteral("c2lnbmF0dXJl")},
            {QStringLiteral("releasedAt"), QStringLiteral("2026-11-18T00:00:00Z")}};
}

QJsonObject entry(const QString &id, const QJsonValue &latest = release())
{
    return {{QStringLiteral("id"), id},
            {QStringLiteral("name"), QStringLiteral("Meu Hinário")},
            {QStringLiteral("summary"), QStringLiteral("Letra do hino no telão.")},
            {QStringLiteral("icon"), QStringLiteral("/media/icon.png")},
            {QStringLiteral("category"), QStringLiteral("letras-e-biblia")},
            {QStringLiteral("publisher"), QJsonObject{{QStringLiteral("name"), QStringLiteral("Meu Hinário")},
                                                      {QStringLiteral("verified"), true}}},
            {QStringLiteral("latest"), latest},
            {QStringLiteral("recalled"), QJsonArray{QStringLiteral("0.9.0")}}};
}

QByteArray catalog(const QJsonArray &plugins)
{
    const QJsonObject root{{QStringLiteral("generatedAt"), QStringLiteral("2026-11-18T12:00:00Z")},
                           {QStringLiteral("plugins"), plugins}};
    return QJsonDocument(root).toJson();
}

QJsonObject details()
{
    QJsonObject o = entry(QStringLiteral("br.com.meuhinario"));
    o.remove(QStringLiteral("recalled"));
    o.insert(QStringLiteral("description"), QStringLiteral("Primeiro parágrafo.\n\nSegundo."));
    o.insert(QStringLiteral("publisher"), QJsonObject{{QStringLiteral("name"), QStringLiteral("Meu Hinário")},
                                                     {QStringLiteral("site"), QStringLiteral("https://meuhinario.com.br")},
                                                     {QStringLiteral("verified"), true}});
    o.insert(QStringLiteral("howTo"), QJsonArray{QJsonObject{{QStringLiteral("title"), QStringLiteral("Adicione o input")},
                                                            {QStringLiteral("text"), QStringLiteral("Plugins › Hinário.")}},
                                                QJsonObject{{QStringLiteral("text"), QStringLiteral("sem título")}}});
    o.insert(QStringLiteral("permissions"),
             QJsonArray{QJsonObject{{QStringLiteral("permission"), QStringLiteral("network:meuhinario.com.br")},
                                    {QStringLiteral("reason"), QStringLiteral("Para buscar hinos.")}},
                        QJsonObject{{QStringLiteral("permission"), QStringLiteral("secrets")}},
                        QJsonObject{{QStringLiteral("reason"), QStringLiteral("sem permissão")}}});
    o.insert(QStringLiteral("compatibility"),
             QJsonObject{{QStringLiteral("fourclipMin"), QStringLiteral("1.0.0")},
                         {QStringLiteral("platforms"), QJsonArray{QStringLiteral("macos-arm64"), QStringLiteral("windows-x64")}},
                         {QStringLiteral("requirements"), QJsonArray{QStringLiteral("Conta Meu Hinário gratuita")}}});
    o.insert(QStringLiteral("screenshots"), QJsonArray{QJsonObject{{QStringLiteral("url"), QStringLiteral("/media/telao.png")},
                                                                  {QStringLiteral("caption"), QStringLiteral("Telão")}}});
    o.insert(QStringLiteral("versions"),
             QJsonArray{QJsonObject{{QStringLiteral("version"), QStringLiteral("1.0.0")},
                                    {QStringLiteral("releasedAt"), QStringLiteral("2026-11-18T00:00:00Z")},
                                    {QStringLiteral("channel"), QStringLiteral("stable")},
                                    {QStringLiteral("notes"), QStringLiteral("Primeira versão.")}},
                        QJsonObject{{QStringLiteral("version"), QStringLiteral("0.9.0")},
                                    {QStringLiteral("recalled"), true}},
                        QJsonObject{{QStringLiteral("version"), QStringLiteral("beta")}}});
    return o;
}

} // namespace

class TestStoreParsing : public QObject
{
    Q_OBJECT

private slots:
    void catalogReadsEveryField()
    {
        const auto result = StoreCatalog::parse(catalog({entry(QStringLiteral("br.com.meuhinario"))}));
        QVERIFY(result.ok());
        const StoreCatalog &c = result.value();
        QCOMPARE(c.generatedAt, QDateTime(QDate(2026, 11, 18), QTime(12, 0), QTimeZone::UTC));
        QCOMPARE(c.plugins.size(), 1);
        const StoreCatalogEntry &e = c.plugins.first();
        QCOMPARE(e.id, QStringLiteral("br.com.meuhinario"));
        QCOMPARE(e.publisher.name, QStringLiteral("Meu Hinário"));
        QVERIFY(e.publisher.verified);
        QCOMPARE(e.latest.version, QStringLiteral("1.0.0"));
        QCOMPARE(e.latest.size, 2400000);
        QCOMPARE(e.latest.sha256, QString(64, QLatin1Char('a'))); // normalizado em minúsculas
        QCOMPARE(e.latest.url, QUrl(QStringLiteral("/packages/meuhinario-1.0.0.fourclipplugin")));
        QCOMPARE(e.recalled, QStringList{QStringLiteral("0.9.0")});
        QVERIFY(c.find(QStringLiteral("br.com.meuhinario")));
        QVERIFY(!c.find(QStringLiteral("br.com.outro")));
    }

    void catalogAcceptsPublisherAsText()
    {
        QJsonObject e = entry(QStringLiteral("br.com.meuhinario"));
        e.insert(QStringLiteral("publisher"), QStringLiteral("Exemplo"));
        const auto result = StoreCatalog::parse(catalog({e}));
        QVERIFY(result.ok());
        QCOMPARE(result.value().plugins.first().publisher.name, QStringLiteral("Exemplo"));
        QVERIFY(!result.value().plugins.first().publisher.verified);
    }

    void catalogSkipsInvalidEntries()
    {
        QJsonObject badRelease = release();
        badRelease.insert(QStringLiteral("sha256"), QStringLiteral("123"));
        QJsonObject badApi = release();
        badApi.insert(QStringLiteral("apiMin"), 3);
        const QJsonArray plugins{entry(QStringLiteral("Br.Com/Errado")),
                                 entry(QStringLiteral("br.com.sem"), QJsonValue()),
                                 entry(QStringLiteral("br.com.hash"), badRelease),
                                 entry(QStringLiteral("br.com.api"), badApi),
                                 entry(QStringLiteral("br.com.versao"), release(QStringLiteral("1.0"))),
                                 entry(QStringLiteral("br.com.ok")),
                                 entry(QStringLiteral("br.com.ok"))};
        const auto result = StoreCatalog::parse(catalog(plugins));
        QVERIFY(result.ok());
        QCOMPARE(result.value().plugins.size(), 1);
        QCOMPARE(result.value().plugins.first().id, QStringLiteral("br.com.ok"));
    }

    void catalogRejectsInvalidJson_data()
    {
        QTest::addColumn<QByteArray>("json");
        QTest::newRow("texto") << QByteArray("<html>erro</html>");
        QTest::newRow("lista") << QByteArray("[]");
        QTest::newRow("sem plugins") << QByteArray("{\"generatedAt\":\"2026-11-18T12:00:00Z\"}");
        QTest::newRow("plugins não é lista") << QByteArray("{\"plugins\":{}}");
    }

    void catalogRejectsInvalidJson()
    {
        QFETCH(QByteArray, json);
        const auto result = StoreCatalog::parse(json);
        QVERIFY(!result.ok());
        QVERIFY(!result.error().isEmpty());
    }

    void detailsReadsWhatThePluginPageShows()
    {
        const auto result = StorePluginDetails::parse(QJsonDocument(details()).toJson());
        QVERIFY(result.ok());
        const StorePluginDetails &d = result.value();
        QCOMPARE(d.id, QStringLiteral("br.com.meuhinario"));
        QCOMPARE(d.description, QStringLiteral("Primeiro parágrafo.\n\nSegundo."));
        QCOMPARE(d.publisher.site, QUrl(QStringLiteral("https://meuhinario.com.br")));
        QCOMPARE(d.howTo.size(), 1);
        QCOMPARE(d.permissions.size(), 2);
        QCOMPARE(d.permissions.first().permission, QStringLiteral("network:meuhinario.com.br"));
        QCOMPARE(d.permissions.first().reason, QStringLiteral("Para buscar hinos."));
        QCOMPARE(d.compatibility.fourclipMin, QStringLiteral("1.0.0"));
        QCOMPARE(d.compatibility.platforms.size(), 2);
        QCOMPARE(d.compatibility.requirements, QStringList{QStringLiteral("Conta Meu Hinário gratuita")});
        QCOMPARE(d.screenshots.size(), 1);
        QCOMPARE(d.screenshots.first().caption, QStringLiteral("Telão"));
        QCOMPARE(d.versions.size(), 2);
        QCOMPARE(d.versions.first().notes, QStringLiteral("Primeira versão."));
        QVERIFY(d.versions.last().recalled);
        QVERIFY(d.latest.has_value());
        QCOMPARE(d.latest->version, QStringLiteral("1.0.0"));
    }

    void detailsWithoutPackageForThePlatform()
    {
        QJsonObject o = details();
        o.remove(QStringLiteral("latest"));
        const auto result = StorePluginDetails::parse(QJsonDocument(o).toJson());
        QVERIFY(result.ok());
        QVERIFY(!result.value().latest.has_value());
    }

    void detailsRequireIdAndName()
    {
        QJsonObject noId = details();
        noId.remove(QStringLiteral("id"));
        QJsonObject noName = details();
        noName.remove(QStringLiteral("name"));
        QVERIFY(!StorePluginDetails::parse(QJsonDocument(noId).toJson()).ok());
        QVERIFY(!StorePluginDetails::parse(QJsonDocument(noName).toJson()).ok());
        QVERIFY(!StorePluginDetails::parse(QByteArray("{")).ok());
    }

    void endpointsBuildApiUrls()
    {
        StoreQuery query;
        query.fourclipVersion = QStringLiteral("1.4.0");
        query.platform = QStringLiteral("macos-arm64");
        const StoreEndpoints endpoints(QUrl(QStringLiteral("https://loja.example/fourclip")));
        const QUrl catalogUrl = endpoints.catalog(query);
        QCOMPARE(catalogUrl.path(), QStringLiteral("/fourclip/api/v1/catalog"));
        const QUrlQuery items(catalogUrl);
        QCOMPARE(items.queryItemValue(QStringLiteral("fourclip")), QStringLiteral("1.4.0"));
        QCOMPARE(items.queryItemValue(QStringLiteral("platform")), QStringLiteral("macos-arm64"));
        QCOMPARE(items.queryItemValue(QStringLiteral("channel")), QStringLiteral("stable"));
        QCOMPARE(endpoints.details(QStringLiteral("br.com.meuhinario"), query).path(),
                 QStringLiteral("/fourclip/api/v1/plugins/br.com.meuhinario"));
    }

    void endpointsResolveStoreUrls()
    {
        const StoreEndpoints endpoints(QUrl(QStringLiteral("https://loja.example/")));
        QCOMPARE(endpoints.resolve(QUrl(QStringLiteral("/packages/a.fourclipplugin"))),
                 QUrl(QStringLiteral("https://loja.example/packages/a.fourclipplugin")));
        QCOMPARE(endpoints.resolve(QUrl(QStringLiteral("https://cdn.example/a.fourclipplugin"))),
                 QUrl(QStringLiteral("https://cdn.example/a.fourclipplugin")));
        QVERIFY(endpoints.resolve(QUrl(QStringLiteral("http://cdn.example/a.fourclipplugin"))).isEmpty());
        QVERIFY(!StoreEndpoints().isConfigured());
    }

    void onlyHttpsOrLocalHttpIsAllowed_data()
    {
        QTest::addColumn<QString>("url");
        QTest::addColumn<bool>("allowed");
        QTest::newRow("https") << QStringLiteral("https://loja.example/a") << true;
        QTest::newRow("http externo") << QStringLiteral("http://loja.example/a") << false;
        QTest::newRow("http 127.0.0.1") << QStringLiteral("http://127.0.0.1:8080/a") << true;
        QTest::newRow("http localhost") << QStringLiteral("http://localhost/a") << true;
        QTest::newRow("http ::1") << QStringLiteral("http://[::1]:9000/a") << true;
        QTest::newRow("http localhost.example") << QStringLiteral("http://localhost.example/a") << false;
        QTest::newRow("ftp") << QStringLiteral("ftp://loja.example/a") << false;
        QTest::newRow("arquivo") << QStringLiteral("file:///etc/passwd") << false;
        QTest::newRow("com usuário") << QStringLiteral("https://u:s@loja.example/a") << false;
    }

    void onlyHttpsOrLocalHttpIsAllowed()
    {
        QFETCH(QString, url);
        QFETCH(bool, allowed);
        QCOMPARE(StoreEndpoints::isAllowed(QUrl(url)), allowed);
    }
};

QTEST_GUILESS_MAIN(TestStoreParsing)
#include "tst_store_parsing.moc"
