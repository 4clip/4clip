#include "ApiSamples.h"
#include "FakeTransport.h"
#include "MeuHinarioClient.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTest>

using namespace fourclip::meuhinario;
using fourclip::plugincommon::FakeTransport;

namespace {

// Espera o callback e devolve o resultado.
template<typename T>
struct Capture
{
    std::optional<ApiResult<T>> result;
    ApiCallback<T> callback()
    {
        return [this](const ApiResult<T> &r) { result = r; };
    }
    bool wait() { return QTest::qWaitFor([this] { return result.has_value(); }); }
};

const QString Hymnals = QStringLiteral("GET /api/v1/hymnals");

} // namespace

class TestClient : public QObject
{
    Q_OBJECT

private slots:
    void hymnalsSendsTokenAndParses()
    {
        FakeTransport transport;
        MeuHinarioClient client(&transport);
        client.setToken(QStringLiteral("tok"));
        transport.replyJson(Hymnals, 200, samples::dataList({samples::hymnalJson(1, QStringLiteral("Harpa"), 640)}));
        Capture<QList<Hymnal>> capture;
        client.hymnals(this, capture.callback());
        QVERIFY(capture.wait());
        QVERIFY(capture.result->ok());
        QCOMPARE(capture.result->value.size(), 1);
        QCOMPARE(capture.result->value.first().hymnCount, 640);
        QCOMPARE(transport.requests.first().bearerToken, QStringLiteral("tok"));
    }

    void hymnsBuildsQuery()
    {
        FakeTransport transport;
        MeuHinarioClient client(&transport);
        transport.replyJson(QStringLiteral("GET /api/v1/hymns"), 200,
            {{QStringLiteral("data"), QJsonArray()}, {QStringLiteral("current_page"), 2}, {QStringLiteral("last_page"), 3}});
        Capture<HymnPage> capture;
        client.hymns({QStringLiteral(" graça "), 4, true, 2}, this, capture.callback());
        QVERIFY(capture.wait());
        QVERIFY(capture.result->ok());
        QCOMPARE(capture.result->value.lastPage, 3);
        const QUrlQuery query = transport.requests.first().query;
        QCOMPARE(query.queryItemValue(QStringLiteral("q")), QStringLiteral("graça"));
        QCOMPARE(query.queryItemValue(QStringLiteral("hymnal")), QStringLiteral("4"));
        QCOMPARE(query.queryItemValue(QStringLiteral("favorites")), QStringLiteral("1"));
        QCOMPARE(query.queryItemValue(QStringLiteral("page")), QStringLiteral("2"));
    }

    void unauthorizedMeansSessionExpired()
    {
        FakeTransport transport;
        MeuHinarioClient client(&transport);
        QSignalSpy expired(&client, &MeuHinarioClient::sessionExpired);
        transport.replyJson(Hymnals, 401, {{QStringLiteral("message"), QStringLiteral("Unauthenticated.")}});
        Capture<QList<Hymnal>> capture;
        client.hymnals(this, capture.callback());
        QVERIFY(capture.wait());
        QCOMPARE(capture.result->error, ApiError::SessionExpired);
        QCOMPARE(expired.size(), 1);
    }

    void mapsErrors_data()
    {
        QTest::addColumn<int>("status");
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<ApiError>("error");
        QTest::newRow("offline") << 0 << QByteArray() << ApiError::Network;
        QTest::newRow("403") << 403 << QByteArray("{}") << ApiError::Forbidden;
        QTest::newRow("404") << 404 << QByteArray("{}") << ApiError::NotFound;
        QTest::newRow("429") << 429 << QByteArray("{}") << ApiError::Rejected;
        QTest::newRow("503") << 503 << QByteArray() << ApiError::Server;
        QTest::newRow("html") << 200 << QByteArray("<html>") << ApiError::InvalidResponse;
        QTest::newRow("sem data") << 200 << QByteArray("{\"x\":1}") << ApiError::InvalidResponse;
    }

    void mapsErrors()
    {
        QFETCH(int, status);
        QFETCH(QByteArray, body);
        QFETCH(ApiError, error);
        FakeTransport transport;
        MeuHinarioClient client(&transport);
        if (status == 0)
            transport.replyOffline(Hymnals);
        else
            transport.reply(Hymnals, status, body);
        Capture<QList<Hymnal>> capture;
        client.hymnals(this, capture.callback());
        QVERIFY(capture.wait());
        QCOMPARE(capture.result->error, error);
        QVERIFY(!errorText(error).isEmpty());
    }

    void hymnById()
    {
        FakeTransport transport;
        MeuHinarioClient client(&transport);
        transport.replyJson(QStringLiteral("GET /api/v1/hymns/15"), 200,
            {{QStringLiteral("data"), samples::hymnJson(15, 3, 1, QStringLiteral("Castelo forte"))}});
        Capture<Hymn> capture;
        client.hymn(15, this, capture.callback());
        QVERIFY(capture.wait());
        QCOMPARE(capture.result->value.name, QStringLiteral("Castelo forte"));
    }

    void packageAsksOnlyIfChanged()
    {
        FakeTransport transport;
        MeuHinarioClient client(&transport);
        const QString route = QStringLiteral("GET /api/v1/hymnals/4/package");
        transport.reply(route, 304, {});
        transport.replyJson(route, 200, samples::packageJson(4, {samples::hymnJson(1, 1, 4, QStringLiteral("A"))}, QStringLiteral("new")));

        Capture<std::optional<HymnalPackage>> unchanged;
        client.hymnalPackage(4, QStringLiteral("old"), this, unchanged.callback());
        QVERIFY(unchanged.wait());
        QVERIFY(unchanged.result->ok());
        QVERIFY(!unchanged.result->value.has_value());
        const auto header = transport.requests.first().headers.first();
        QCOMPARE(header.first, QByteArray("If-None-Match"));
        QCOMPARE(header.second, QByteArray("\"old\""));

        Capture<std::optional<HymnalPackage>> changed;
        client.hymnalPackage(4, {}, this, changed.callback());
        QVERIFY(changed.wait());
        QCOMPARE(changed.result->value->checksum, QStringLiteral("new"));
        QVERIFY(transport.requests.last().headers.isEmpty());
    }

    void settingsAndImage()
    {
        FakeTransport transport;
        MeuHinarioClient client(&transport);
        transport.replyJson(QStringLiteral("GET /api/v1/presentation-settings"), 200,
            samples::dataList({samples::settingJson(1, true), samples::settingJson(2, false)}));
        transport.reply(QStringLiteral("GET /api/v1/presentation-settings/1/image"), 200, samples::pngBytes(), "image/png");
        transport.reply(QStringLiteral("GET /api/v1/presentation-settings/2/image"), 200, QByteArray("not an image"));

        Capture<QList<PresentationSetting>> settings;
        client.presentationSettings(this, settings.callback());
        QVERIFY(settings.wait());
        QCOMPARE(settings.result->value.size(), 2);

        Capture<BackgroundImage> image;
        client.settingImage(1, this, image.callback());
        QVERIFY(image.wait());
        QCOMPARE(image.result->value.extension, QStringLiteral("png"));

        Capture<BackgroundImage> garbage;
        client.settingImage(2, this, garbage.callback());
        QVERIFY(garbage.wait());
        QCOMPARE(garbage.result->error, ApiError::InvalidResponse);
    }

    void deviceCodeFlow()
    {
        FakeTransport transport;
        MeuHinarioClient client(&transport);
        transport.replyJson(QStringLiteral("POST /api/v1/device-codes"), 201,
            {{QStringLiteral("device_code"), QStringLiteral("dc")}, {QStringLiteral("user_code"), QStringLiteral("AB-CD")},
                {QStringLiteral("expires_in"), 600}, {QStringLiteral("interval"), 5}});
        Capture<DeviceCode> code;
        client.requestDeviceCode(QStringLiteral("4clip · Mac"), this, code.callback());
        QVERIFY(code.wait());
        QCOMPARE(code.result->value.deviceCode, QStringLiteral("dc"));
        QVERIFY(transport.requests.first().bearerToken.isEmpty());
        const QJsonObject body = QJsonDocument::fromJson(transport.requests.first().jsonBody).object();
        QCOMPARE(body.value(QStringLiteral("device_name")).toString(), QStringLiteral("4clip · Mac"));
        // O site devolve a pessoa ao 4clip depois de autorizar.
        QCOMPARE(body.value(QStringLiteral("client")).toString(), QStringLiteral("4clip"));
    }

    void devicePollStatuses_data()
    {
        QTest::addColumn<int>("status");
        QTest::addColumn<QString>("error");
        QTest::addColumn<DevicePoll::Status>("expected");
        QTest::addColumn<ApiError>("apiError");
        QTest::newRow("pending") << 400 << QStringLiteral("authorization_pending") << DevicePoll::Status::Pending << ApiError::None;
        QTest::newRow("slow") << 400 << QStringLiteral("slow_down") << DevicePoll::Status::SlowDown << ApiError::None;
        QTest::newRow("expired") << 400 << QStringLiteral("expired_token") << DevicePoll::Status::Expired << ApiError::None;
        QTest::newRow("denied") << 400 << QStringLiteral("access_denied") << DevicePoll::Status::Denied << ApiError::None;
        QTest::newRow("desconhecido") << 400 << QStringLiteral("whatever") << DevicePoll::Status::Pending << ApiError::Rejected;
        QTest::newRow("422") << 422 << QString() << DevicePoll::Status::Pending << ApiError::Rejected;
    }

    void devicePollStatuses()
    {
        QFETCH(int, status);
        QFETCH(QString, error);
        QFETCH(DevicePoll::Status, expected);
        QFETCH(ApiError, apiError);
        FakeTransport transport;
        MeuHinarioClient client(&transport);
        transport.replyJson(QStringLiteral("POST /api/v1/device-codes/token"), status, {{QStringLiteral("error"), error}});
        Capture<DevicePoll> poll;
        client.pollDeviceToken(QStringLiteral("dc"), this, poll.callback());
        QVERIFY(poll.wait());
        QCOMPARE(poll.result->error, apiError);
        QCOMPARE(poll.result->value.status, expected);
    }

    void devicePollGranted()
    {
        FakeTransport transport;
        MeuHinarioClient client(&transport);
        transport.replyJson(QStringLiteral("POST /api/v1/device-codes/token"), 200,
            {{QStringLiteral("token"), QStringLiteral("1|xyz")}, {QStringLiteral("expires_at"), QStringLiteral("2027-01-01T00:00:00Z")},
                {QStringLiteral("user"), QJsonObject{{QStringLiteral("id"), 3}, {QStringLiteral("name"), QStringLiteral("Ana")}}}});
        Capture<DevicePoll> poll;
        client.pollDeviceToken(QStringLiteral("dc"), this, poll.callback());
        QVERIFY(poll.wait());
        QVERIFY(poll.result->ok());
        QCOMPARE(poll.result->value.status, DevicePoll::Status::Granted);
        QCOMPARE(poll.result->value.grant.token, QStringLiteral("1|xyz"));
        QCOMPARE(poll.result->value.grant.user.name, QStringLiteral("Ana"));
    }

    void logoutRevokesAndForgetsToken()
    {
        FakeTransport transport;
        MeuHinarioClient client(&transport);
        client.setToken(QStringLiteral("tok"));
        transport.reply(QStringLiteral("DELETE /api/v1/tokens/current"), 204, {});
        Capture<NoContent> done;
        client.logout(this, done.callback());
        QVERIFY(!client.hasToken());
        QVERIFY(done.wait());
        QVERIFY(done.result->ok());
        QCOMPARE(transport.requests.first().bearerToken, QStringLiteral("tok"));
    }

    void destroyedContextSkipsCallback()
    {
        FakeTransport transport;
        MeuHinarioClient client(&transport);
        transport.replyJson(Hymnals, 200, samples::dataList({}));
        bool called = false;
        auto *context = new QObject;
        client.hymnals(context, [&called](const ApiResult<QList<Hymnal>> &) { called = true; });
        delete context;
        QTest::qWait(20);
        QVERIFY(!called);
    }
};

QTEST_GUILESS_MAIN(TestClient)
#include "tst_mh_client.moc"
