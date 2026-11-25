#include "BibleClient.h"
#include "DownloadSamples.h"

#include <QTest>

using namespace fourclip::biblia;
using fourclip::plugincommon::FakeTransport;
using samples::Capture;

namespace {

using PackageCapture = Capture<std::optional<DownloadedPackage>>;

BibleError packageError(BibleClient &client, const QString &id, QObject *context)
{
    PackageCapture capture;
    client.package(id, QString(), context, capture.callback());
    if (!capture.wait())
        return BibleError::None;
    return capture.result->error;
}

} // namespace

class ClientTest : public QObject
{
    Q_OBJECT

private slots:
    void versionsParsesTheList()
    {
        FakeTransport transport;
        BibleClient client(&transport);
        transport.replyJson(samples::VersionsRoute, 200,
            samples::versionsBody({samples::versionJson(QStringLiteral("mini"), QStringLiteral("abc")),
                samples::versionJson(QStringLiteral("Inválida"), QStringLiteral("x"))}));
        Capture<QList<VersionInfo>> capture;
        client.versions(this, capture.callback());
        QVERIFY(capture.wait());
        QVERIFY(capture.result->ok());
        QCOMPARE(capture.result->value.size(), 1); // id inválido fica de fora
        const VersionInfo version = capture.result->value.first();
        QCOMPARE(version.id, QStringLiteral("mini"));
        QCOMPARE(version.abbreviation, QStringLiteral("BT"));
        QCOMPARE(version.checksum, QStringLiteral("abc"));
        QVERIFY(version.partial);
        QVERIFY(transport.requests.first().bearerToken.isEmpty()); // sem conta
    }

    void versionsErrors()
    {
        FakeTransport transport;
        BibleClient client(&transport);
        transport.reply(samples::VersionsRoute, 200, QByteArrayLiteral("<html>"));
        transport.replyOffline(samples::VersionsRoute);
        Capture<QList<VersionInfo>> invalid;
        client.versions(this, invalid.callback());
        QVERIFY(invalid.wait());
        QCOMPARE(invalid.result->error, BibleError::InvalidPackage);
        Capture<QList<VersionInfo>> offline;
        client.versions(this, offline.callback());
        QVERIFY(offline.wait());
        QCOMPARE(offline.result->error, BibleError::Network);
    }

    void packageAcceptsTheRightChecksum()
    {
        FakeTransport transport;
        BibleClient client(&transport);
        const QByteArray body = samples::miniBytes();
        samples::replyPackage(transport, QStringLiteral("mini"), body, QByteArrayLiteral("sum-1"));
        PackageCapture capture;
        client.package(QStringLiteral("mini"), QString(), this, capture.callback());
        QVERIFY(capture.wait());
        QVERIFY(capture.result->ok());
        QVERIFY(capture.result->value.has_value());
        const DownloadedPackage &downloaded = *capture.result->value;
        QCOMPARE(downloaded.bytes, body);
        QCOMPARE(downloaded.sha256, QString::fromLatin1(samples::sha256Hex(body)));
        QCOMPARE(downloaded.etag, QStringLiteral("sum-1"));
        QCOMPARE(downloaded.package.version().id, QStringLiteral("mini"));
        QCOMPARE(transport.routes(), QStringList{samples::packageRoute(QStringLiteral("mini"))});
        QVERIFY(transport.requests.first().headers.isEmpty()); // sem checksum conhecido, sem If-None-Match
    }

    void checksumHeaderIsCaseInsensitiveHex()
    {
        FakeTransport transport;
        BibleClient client(&transport);
        const QByteArray body = samples::miniBytes();
        transport.reply(samples::packageRoute(QStringLiteral("mini")), 200, body, {},
            {{QByteArrayLiteral("x-content-sha256"), samples::sha256Hex(body).toUpper()}});
        QCOMPARE(packageError(client, QStringLiteral("mini"), this), BibleError::None);
    }

    void missingOrWrongChecksumIsRejected()
    {
        FakeTransport transport;
        BibleClient client(&transport);
        const QByteArray body = samples::miniBytes();
        transport.reply(samples::packageRoute(QStringLiteral("mini")), 200, body);
        QCOMPARE(packageError(client, QStringLiteral("mini"), this), BibleError::ChecksumMismatch);
        transport.reply(samples::packageRoute(QStringLiteral("mini")), 200, body, {},
            samples::packageHeaders(body + ' '));
        QCOMPARE(packageError(client, QStringLiteral("mini"), this), BibleError::ChecksumMismatch);
    }

    void tooLargeIsRejected()
    {
        FakeTransport transport;
        BibleClient client(&transport);
        const QByteArray body(BibleClient::MaxPackageBytes + 1, ' ');
        samples::replyPackage(transport, QStringLiteral("mini"), body);
        QCOMPARE(packageError(client, QStringLiteral("mini"), this), BibleError::TooLarge);
    }

    void notModifiedSendsIfNoneMatch()
    {
        FakeTransport transport;
        BibleClient client(&transport);
        transport.reply(samples::packageRoute(QStringLiteral("mini")), 304, {});
        PackageCapture capture;
        client.package(QStringLiteral("mini"), QStringLiteral("sum-1"), this, capture.callback());
        QVERIFY(capture.wait());
        QVERIFY(capture.result->ok());
        QVERIFY(!capture.result->value.has_value());
        const auto headers = transport.requests.first().headers;
        QCOMPARE(headers.size(), 1);
        QCOMPARE(headers.first().first, QByteArrayLiteral("If-None-Match"));
        QCOMPARE(headers.first().second, QByteArrayLiteral("\"sum-1\""));
    }

    void httpErrors()
    {
        FakeTransport transport;
        BibleClient client(&transport);
        const QString route = samples::packageRoute(QStringLiteral("mini"));
        transport.reply(route, 404, {});
        QCOMPARE(packageError(client, QStringLiteral("mini"), this), BibleError::NotFound);
        transport.reply(route, 429, {});
        QCOMPARE(packageError(client, QStringLiteral("mini"), this), BibleError::Throttled);
        transport.reply(route, 503, {});
        QCOMPARE(packageError(client, QStringLiteral("mini"), this), BibleError::Server);
        transport.replyOffline(route);
        QCOMPARE(packageError(client, QStringLiteral("mini"), this), BibleError::Network);
    }

    void invalidOrForeignPackageIsRejected()
    {
        FakeTransport transport;
        BibleClient client(&transport);
        const QByteArray broken = QByteArrayLiteral("{\"schema_version\": 2}");
        samples::replyPackage(transport, QStringLiteral("mini"), broken);
        QCOMPARE(packageError(client, QStringLiteral("mini"), this), BibleError::InvalidPackage);
        samples::replyPackage(transport, QStringLiteral("outra"), samples::miniBytes()); // id "mini" no corpo
        QCOMPARE(packageError(client, QStringLiteral("outra"), this), BibleError::InvalidPackage);
    }

    void invalidIdNeverReachesTheNetwork()
    {
        FakeTransport transport;
        BibleClient client(&transport);
        QCOMPARE(packageError(client, QStringLiteral("../segredo"), this), BibleError::NotFound);
        QCOMPARE(packageError(client, QString(), this), BibleError::NotFound);
        QVERIFY(transport.requests.isEmpty());
        QVERIFY(BibleClient::isValidId(QStringLiteral("porbrbsl")));
        QVERIFY(!BibleClient::isValidId(QStringLiteral("POR")));
    }
};

QTEST_GUILESS_MAIN(ClientTest)
#include "tst_bb_client.moc"
