#include "S3Config.h"

#include <QTest>

using namespace fourclip;

namespace {

S3Config complete(const QString &endpoint)
{
    S3Config config;
    config.endpoint = endpoint;
    config.bucket = QStringLiteral("gravacoes");
    config.accessKey = QStringLiteral("AKIDFOURCLIP");
    config.secretKey = QStringLiteral("segredo");
    return config;
}

} // namespace

// Endereço do servidor S3: sem esquema é https (como o B2, o R2 e o Wasabi mostram), http só
// para servidor na rede local; balde no caminho ou no nome do servidor.
class TestS3Config : public QObject
{
    Q_OBJECT

private slots:
    void endpointWithoutSchemeIsHttps()
    {
        const S3Config config = complete(QStringLiteral("s3.us-east-005.backblazeb2.com"));
        QCOMPARE(config.endpointUrl(), QUrl(QStringLiteral("https://s3.us-east-005.backblazeb2.com")));
        QCOMPARE(config.objectUrl(QStringLiteral("a/b.mp4")),
                 QUrl(QStringLiteral("https://s3.us-east-005.backblazeb2.com/gravacoes/a/b.mp4")));
        QVERIFY(config.problem().isEmpty());
    }

    void emptyEndpointIsAwsByRegion()
    {
        S3Config config = complete({});
        config.region = QStringLiteral("sa-east-1");
        QCOMPARE(config.endpointUrl(), QUrl(QStringLiteral("https://s3.sa-east-1.amazonaws.com")));
        QCOMPARE(config.objectUrl({}), QUrl(QStringLiteral("https://gravacoes.s3.sa-east-1.amazonaws.com/")));
    }

    void plainHttpOnlyInsideTheLocalNetwork_data()
    {
        QTest::addColumn<QString>("endpoint");
        QTest::addColumn<bool>("accepted");
        QTest::newRow("internet") << QStringLiteral("http://s3.wasabisys.com") << false;
        QTest::newRow("ip público") << QStringLiteral("http://8.8.8.8:9000") << false;
        QTest::newRow("loopback") << QStringLiteral("http://127.0.0.1:9000") << true;
        QTest::newRow("rede da igreja") << QStringLiteral("http://192.168.0.20:9000") << true;
        QTest::newRow("rede 10") << QStringLiteral("http://10.1.2.3:9000") << true;
        QTest::newRow("localhost") << QStringLiteral("http://localhost:9000") << true;
        QTest::newRow("mdns") << QStringLiteral("http://minio.local:9000") << true;
        QTest::newRow("https") << QStringLiteral("https://s3.wasabisys.com") << true;
    }

    void plainHttpOnlyInsideTheLocalNetwork()
    {
        QFETCH(QString, endpoint);
        QFETCH(bool, accepted);
        const CloudMessage problem = complete(endpoint).problem();
        QCOMPARE(problem.isEmpty(), accepted);
        if (!accepted)
            QVERIFY(problem.text().contains(QStringLiteral("https")));
    }

    void incompleteConfigSaysWhatIsMissing()
    {
        S3Config config = complete(QStringLiteral("https://s3.wasabisys.com"));
        config.secretKey.clear();
        QVERIFY(config.problem().text().contains(QStringLiteral("segredo")));
        config = complete(QStringLiteral("ftp://servidor"));
        QVERIFY(config.problem().text().contains(QStringLiteral("inválido")));
    }
};

QTEST_GUILESS_MAIN(TestS3Config)
#include "tst_s3config.moc"
