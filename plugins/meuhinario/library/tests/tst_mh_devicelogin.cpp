#include "DeviceLogin.h"
#include "FakeTransport.h"
#include "MeuHinarioClient.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip::meuhinario;
using fourclip::plugincommon::FakeTransport;
using namespace std::chrono_literals;

namespace {

const QString CodeRoute = QStringLiteral("POST /api/v1/device-codes");
const QString TokenRoute = QStringLiteral("POST /api/v1/device-codes/token");

QJsonObject codeJson(int expiresIn = 600, int interval = 1)
{
    return {{QStringLiteral("device_code"), QStringLiteral("dc-1")}, {QStringLiteral("user_code"), QStringLiteral("WXYZ-1234")},
        {QStringLiteral("verification_uri"), QStringLiteral("https://meuhinario.com.br/dispositivo")},
        {QStringLiteral("verification_uri_complete"), QStringLiteral("https://meuhinario.com.br/dispositivo?code=WXYZ-1234")},
        {QStringLiteral("expires_in"), expiresIn}, {QStringLiteral("interval"), interval}};
}

QJsonObject pollError(const char *error)
{
    return {{QStringLiteral("error"), QLatin1String(error)}};
}

QJsonObject grantJson()
{
    return {{QStringLiteral("token"), QStringLiteral("9|secret")}, {QStringLiteral("expires_at"), QStringLiteral("2027-02-15T00:00:00Z")},
        {QStringLiteral("user"), QJsonObject{{QStringLiteral("id"), 5}, {QStringLiteral("name"), QStringLiteral("Pr. João")},
                                     {QStringLiteral("email"), QStringLiteral("joao@example.com")}}}};
}

struct Fixture
{
    FakeTransport transport;
    MeuHinarioClient client{&transport};
    DeviceLogin login{&client};

    Fixture() { login.setSecondDuration(2ms); }

    bool waitFor(DeviceLogin::State state)
    {
        return QTest::qWaitFor([this, state] { return login.state() == state; }, 2000);
    }
};

} // namespace

class TestDeviceLogin : public QObject
{
    Q_OBJECT

private slots:
    void approvesAfterPending()
    {
        Fixture f;
        f.transport.replyJson(CodeRoute, 201, codeJson());
        f.transport.replyJson(TokenRoute, 400, pollError("authorization_pending"));
        f.transport.replyJson(TokenRoute, 200, grantJson());
        QSignalSpy approved(&f.login, &DeviceLogin::approved);
        QSignalSpy code(&f.login, &DeviceLogin::codeChanged);

        f.login.start(QStringLiteral("4clip · Mac"));
        QCOMPARE(f.login.state(), DeviceLogin::State::Requesting);
        QVERIFY(f.waitFor(DeviceLogin::State::WaitingApproval));
        QCOMPARE(f.login.userCode(), QStringLiteral("WXYZ-1234"));
        QVERIFY(f.login.verificationUriComplete().endsWith(QStringLiteral("WXYZ-1234")));
        QVERIFY(f.login.expiresAt() > QDateTime::currentDateTimeUtc().addSecs(590));
        QCOMPARE(code.size(), 1);

        QVERIFY(f.waitFor(DeviceLogin::State::Approved));
        QCOMPARE(approved.size(), 1);
        const auto grant = approved.first().first().value<DeviceGrant>();
        QCOMPARE(grant.token, QStringLiteral("9|secret"));
        QCOMPARE(grant.user.email, QStringLiteral("joao@example.com"));
        QCOMPARE(f.transport.routes().count(TokenRoute), 2);
    }

    void slowDownAddsFiveSeconds()
    {
        Fixture f;
        f.transport.replyJson(CodeRoute, 201, codeJson(600, 2));
        f.transport.replyJson(TokenRoute, 400, pollError("slow_down"));
        f.transport.replyJson(TokenRoute, 200, grantJson());
        f.login.start(QStringLiteral("4clip"));
        QVERIFY(f.waitFor(DeviceLogin::State::Approved));
        QCOMPARE(f.login.pollIntervalSeconds(), 2 + DeviceLogin::SlowDownStepSeconds);
    }

    void deniedAndExpiredFromServer()
    {
        Fixture denied;
        denied.transport.replyJson(CodeRoute, 201, codeJson());
        denied.transport.replyJson(TokenRoute, 400, pollError("access_denied"));
        denied.login.start(QStringLiteral("4clip"));
        QVERIFY(denied.waitFor(DeviceLogin::State::Denied));

        Fixture expired;
        expired.transport.replyJson(CodeRoute, 201, codeJson());
        expired.transport.replyJson(TokenRoute, 400, pollError("expired_token"));
        expired.login.start(QStringLiteral("4clip"));
        QVERIFY(expired.waitFor(DeviceLogin::State::Expired));
    }

    void expiresLocallyAndKeepsPollingOnNetworkErrors()
    {
        Fixture f;
        f.transport.replyJson(CodeRoute, 201, codeJson(100, 1));
        // Sem respostas para o token: o FakeTransport responde "sem internet" a cada consulta.
        f.login.start(QStringLiteral("4clip"));
        QVERIFY(f.waitFor(DeviceLogin::State::Expired));
        QVERIFY(f.transport.routes().count(TokenRoute) >= 2);
    }

    void failsWhenCodeRequestFails()
    {
        Fixture f;
        f.transport.replyJson(CodeRoute, 422, {});
        f.login.start(QStringLiteral("4clip"));
        QVERIFY(f.waitFor(DeviceLogin::State::Failed));
        QVERIFY(!f.login.errorText().isEmpty());
    }

    void cancelIgnoresLateAnswers()
    {
        Fixture f;
        f.transport.replyJson(CodeRoute, 201, codeJson());
        f.transport.replyJson(TokenRoute, 200, grantJson());
        QSignalSpy approved(&f.login, &DeviceLogin::approved);
        f.login.start(QStringLiteral("4clip"));
        f.login.cancel();
        QCOMPARE(f.login.state(), DeviceLogin::State::Idle);
        QTest::qWait(30);
        QCOMPARE(f.login.state(), DeviceLogin::State::Idle);
        QVERIFY(f.login.userCode().isEmpty());
        QCOMPARE(approved.size(), 0);
        QCOMPARE(f.transport.routes().count(TokenRoute), 0);
    }
};

QTEST_GUILESS_MAIN(TestDeviceLogin)
#include "tst_mh_devicelogin.moc"
