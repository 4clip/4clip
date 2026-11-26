#include "AccountLogin.h"
#include "LicenseTestSupport.h"

#include <QSignalSpy>
#include <QtTest>

using namespace fourclip;
using State = AccountLogin::State;

// Login da conta por código no navegador, com servidor falso e "segundos" de 1 ms.
class TestAccountLogin : public QObject
{
    Q_OBJECT

    licensetest::FakeLicenseServer m_server;

    static DeviceCodeReply code(int expiresInSecs = 600)
    {
        return {true, QStringLiteral("segredo"), QStringLiteral("BCDF-GHJK"),
                QStringLiteral("https://conta.fourclip.test/dispositivo?code=BCDF-GHJK"), expiresInSecs, 5};
    }

    void startLogin(AccountLogin &login, int expiresInSecs = 600)
    {
        login.setSecondDuration(std::chrono::milliseconds(1));
        login.start(QStringLiteral("4clip · Mac da mídia"));
        std::exchange(m_server.pendingCode, {})(code(expiresInSecs));
    }

private slots:
    void init() { m_server = {}; }

    void showsTheCodeAndDeliversTheTokenWhenApproved()
    {
        AccountLogin login(&m_server);
        QSignalSpy approved(&login, &AccountLogin::approved);
        startLogin(login);
        QCOMPARE(login.state(), State::WaitingApproval);
        QCOMPARE(login.userCode(), QStringLiteral("BCDF-GHJK"));

        QTRY_VERIFY(m_server.pendingPoll);
        std::exchange(m_server.pendingPoll, {})(DevicePollReply::of(DevicePollReply::Status::Pending));
        QTRY_VERIFY(m_server.pendingPoll);
        std::exchange(m_server.pendingPoll, {})(DevicePollReply::of(DevicePollReply::Status::Approved, QStringLiteral("token")));

        QCOMPARE(login.state(), State::Approved);
        QCOMPARE(approved.size(), 1);
        QCOMPARE(approved.first().first().toString(), QStringLiteral("token"));
    }

    void keepsWaitingWhenTheServerIsUnreachable()
    {
        AccountLogin login(&m_server);
        startLogin(login);
        QTRY_VERIFY(m_server.pendingPoll);
        std::exchange(m_server.pendingPoll, {})(DevicePollReply::of(DevicePollReply::Status::Failed));
        QCOMPARE(login.state(), State::WaitingApproval);
        QTRY_VERIFY(m_server.pendingPoll);
    }

    void endsWhenDeniedExpiredOrCancelled()
    {
        AccountLogin login(&m_server);
        startLogin(login);
        QTRY_VERIFY(m_server.pendingPoll);
        std::exchange(m_server.pendingPoll, {})(DevicePollReply::of(DevicePollReply::Status::Denied));
        QCOMPARE(login.state(), State::Denied);
        QVERIFY(login.userCode().isEmpty());

        startLogin(login, 0);
        QTRY_COMPARE(login.state(), State::Expired);
        QVERIFY(login.userCode().isEmpty());
        QVERIFY(login.verificationUrl().isEmpty());

        startLogin(login);
        login.cancel();
        QCOMPARE(login.state(), State::Idle);
        QVERIFY(login.userCode().isEmpty());
    }

    // Bug: o código vencido continuava na tela e "Abrir o navegador de novo" levava a ele.
    void anExpiredCodeLeavesTheScreenAndANewOneCanStart()
    {
        AccountLogin login(&m_server);
        startLogin(login);
        QTRY_VERIFY(m_server.pendingPoll);
        std::exchange(m_server.pendingPoll, {})(DevicePollReply::of(DevicePollReply::Status::Expired));
        QCOMPARE(login.state(), State::Expired);
        QVERIFY(login.userCode().isEmpty());
        QVERIFY(login.verificationUrl().isEmpty());

        startLogin(login);
        QCOMPARE(login.state(), State::WaitingApproval);
        QCOMPARE(login.userCode(), QStringLiteral("BCDF-GHJK"));
    }

    void redeemsTheAccountLinkInOneExchange()
    {
        AccountLogin login(&m_server);
        QSignalSpy approved(&login, &AccountLogin::approved);
        login.redeem(QStringLiteral("abc123"), QStringLiteral("4clip · Mac da mídia"));
        QCOMPARE(login.state(), State::Requesting);
        QCOMPARE(m_server.lastSignInCode, QStringLiteral("abc123"));
        QCOMPARE(m_server.lastDeviceName, QStringLiteral("4clip · Mac da mídia"));

        std::exchange(m_server.pendingRedeem, {})(DevicePollReply::of(DevicePollReply::Status::Approved, QStringLiteral("token")));

        QCOMPARE(login.state(), State::Approved);
        QCOMPARE(approved.size(), 1);
        QCOMPARE(approved.first().first().toString(), QStringLiteral("token"));
        QVERIFY(login.userCode().isEmpty());
        QVERIFY(!m_server.calls.contains(QStringLiteral("poll")));
    }

    void reportsAnExpiredLinkOrAnUnreachableServer()
    {
        AccountLogin login(&m_server);
        QSignalSpy approved(&login, &AccountLogin::approved);
        login.redeem(QStringLiteral("usado"), QStringLiteral("4clip"));
        std::exchange(m_server.pendingRedeem, {})(DevicePollReply::of(DevicePollReply::Status::Expired));
        QCOMPARE(login.state(), State::LinkExpired);

        login.redeem(QStringLiteral("abc"), QStringLiteral("4clip"));
        std::exchange(m_server.pendingRedeem, {})(DevicePollReply::of(DevicePollReply::Status::Failed));
        QCOMPARE(login.state(), State::Failed);
        QCOMPARE(approved.size(), 0);
    }

    void ignoresALinkReplyAfterCancel()
    {
        AccountLogin login(&m_server);
        QSignalSpy approved(&login, &AccountLogin::approved);
        login.redeem(QStringLiteral("abc"), QStringLiteral("4clip"));
        login.cancel();
        std::exchange(m_server.pendingRedeem, {})(DevicePollReply::of(DevicePollReply::Status::Approved, QStringLiteral("token")));
        QCOMPARE(login.state(), State::Idle);
        QCOMPARE(approved.size(), 0);
    }

    void failsWhenNoCodeComesBack()
    {
        AccountLogin login(&m_server);
        login.start(QStringLiteral("4clip"));
        std::exchange(m_server.pendingCode, {})({});
        QCOMPARE(login.state(), State::Failed);
    }
};

QTEST_GUILESS_MAIN(TestAccountLogin)
#include "tst_accountlogin.moc"
