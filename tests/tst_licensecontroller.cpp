#include "AccountLogin.h"
#include "LicenseController.h"
#include "LicenseTestSupport.h"
#include "MemorySecretStore.h"

#include <QSignalSpy>
#include <QTimeZone>
#include <QtTest>

using namespace fourclip;
using licensetest::fingerprint;
using licensetest::licensed;
using Lock = LicenseController::LockReason;

// Regras do LicenseController com servidor, relógio, cofre e disco falsos.
class TestLicenseController : public QObject
{
    Q_OBJECT

    licensetest::Signer m_signer;
    licensetest::FakeLicenseServer m_server;
    licensetest::MemoryLicenseStorage m_storage;
    MemorySecretStore m_secrets;
    QDateTime m_now;
    QList<QUrl> m_opened;

    std::unique_ptr<LicenseController> make(const LicenseKeys &keys)
    {
        LicenseEnvironment env;
        env.server = &m_server;
        env.secrets = &m_secrets;
        env.storage = &m_storage;
        env.clock = [this]() { return m_now; };
        env.machine = {fingerprint(), QStringLiteral("Mac da mídia"), QStringLiteral("0.2.0")};
        env.keys = keys;
        env.accountUrl = QUrl(QStringLiteral("https://conta.fourclip.test/assinatura"));
        env.openUrl = [this](const QUrl &url) { m_opened << url; };
        auto controller = std::make_unique<LicenseController>(env);
        controller->start();
        return controller;
    }

    std::unique_ptr<LicenseController> make() { return make(m_signer.keys()); }

    QByteArray active(int paidDays = 20) const
    {
        return m_signer.license(QStringLiteral("active"), m_now, m_now.addDays(paidDays), 30, true);
    }

    void signedInWith(const QByteArray &storedLicense)
    {
        m_secrets.write(LicenseController::TokenKey, QStringLiteral("token-1"));
        m_storage.stored.token = storedLicense;
    }

private slots:
    void init()
    {
        m_server = {};
        m_storage = {};
        m_secrets = {};
        m_opened.clear();
        m_now = QDateTime(QDate(2026, 12, 1), QTime(12, 0), QTimeZone::UTC);
    }

    void buildsWithoutKeysNeverLock()
    {
        const auto license = make(LicenseKeys());
        QVERIFY(!license->enabled());
        QVERIFY(!license->locked());
        QVERIFY(m_server.calls.isEmpty());
    }

    void asksToSignInOnTheFirstOpening()
    {
        const auto license = make();
        QVERIFY(license->locked());
        QCOMPARE(license->lockReason(), Lock::SignIn);
        QVERIFY(m_server.calls.isEmpty());
    }

    void signingInStartsTheTrialAndOpensTheSwitcher()
    {
        const auto license = make();
        license->signIn();
        QCOMPARE(m_server.calls, QStringList{QStringLiteral("device-code")});
        emit license->login()->approved(QStringLiteral("token-novo"));

        QCOMPARE(m_secrets.read(LicenseController::TokenKey), QStringLiteral("token-novo"));
        QCOMPARE(m_server.lastToken, QStringLiteral("token-novo"));
        QCOMPARE(license->lockReason(), Lock::Activate);
        m_server.replyLicense(licensed(m_signer.license(QStringLiteral("trial"), m_now, m_now.addDays(15), 30, false)));

        QVERIFY(!license->locked());
        QCOMPARE(license->access(), LicenseController::Access::Trial);
        QCOMPARE(license->accountEmail(), QStringLiteral("midia@igreja.org"));
        QVERIFY(!m_storage.stored.token.isEmpty());
    }

    void opensOfflineWithAValidStoredLicense()
    {
        signedInWith(active());
        const auto license = make();
        QVERIFY(!license->locked());
        m_server.replyLicense({}); // sem internet

        QVERIFY(!license->locked());
        QCOMPARE(license->problem(), LicenseController::Problem::Offline);
        QCOMPARE(license->access(), LicenseController::Access::Active);
    }

    void neverLocksWhileTheAppIsOpen()
    {
        signedInWith(active());
        const auto license = make();
        QVERIFY(!license->locked());

        m_now = m_now.addDays(40);
        m_server.replyLicense(licensed(m_signer.license(QStringLiteral("expired"), m_now, {}, 0, false)));
        QVERIFY(!license->locked());
        QCOMPARE(license->access(), LicenseController::Access::Expired);

        license->signOut();
        QVERIFY(!license->locked());
        QVERIFY(!license->signedIn());
    }

    void locksAtTheNextOpeningAfterExpiring()
    {
        signedInWith(m_signer.license(QStringLiteral("trial"), m_now, m_now.addDays(15), 30, false));
        m_now = m_now.addDays(16);
        const auto license = make();
        QVERIFY(license->locked());
        QCOMPARE(license->lockReason(), Lock::Expired);

        // Pagou no site: "Já paguei, verificar" abre na hora.
        license->verifyNow();
        m_server.replyLicense(licensed(active()));
        QVERIFY(!license->locked());
    }

    void explainsAnUsedTrial()
    {
        const auto license = make();
        emit license->login()->approved(QStringLiteral("token"));
        m_server.replyLicense(licensed(m_signer.license(QStringLiteral("expired"), m_now, {}, 0, false), true));
        QCOMPARE(license->lockReason(), Lock::TrialUsed);
    }

    void asksForInternetAfterThirtyDaysOffline()
    {
        signedInWith(active());
        m_now = m_now.addDays(31);
        const auto license = make();
        QCOMPARE(license->lockReason(), Lock::NeedsInternet);
    }

    void movesTheSubscriptionFromAnotherComputer()
    {
        m_secrets.write(LicenseController::TokenKey, QStringLiteral("token"));
        const auto license = make();
        LicenseReply limit;
        limit.kind = LicenseReply::Kind::MachineLimit;
        limit.otherMachine = QStringLiteral("PC antigo");
        limit.releasesLeft = 2;
        m_server.replyLicense(limit);
        QCOMPARE(license->lockReason(), Lock::OtherComputer);
        QCOMPARE(license->otherComputer(), QStringLiteral("PC antigo"));
        QCOMPARE(license->releasesLeft(), 2);

        license->useThisComputer();
        QCOMPARE(m_server.calls.last(), QStringLiteral("replace"));
        m_server.replyLicense(licensed(active()));
        QVERIFY(!license->locked());
        QVERIFY(license->otherComputer().isEmpty());
    }

    void forgetsTheAccountWhenTheServerRefusesTheToken()
    {
        signedInWith(m_signer.license(QStringLiteral("trial"), m_now, m_now.addDays(1), 30, false));
        m_now = m_now.addDays(2);
        const auto license = make();
        m_server.replyLicense(LicenseReply::of(LicenseReply::Kind::Unauthorized));
        QCOMPARE(license->lockReason(), Lock::SignIn);
        QVERIFY(m_secrets.read(LicenseController::TokenKey).isEmpty());
    }

    void releasingThisComputerSignsOut()
    {
        signedInWith(active());
        const auto license = make();
        m_server.replyLicense(licensed(active()));
        license->releaseThisComputer();
        m_server.replyRelease(ReleaseReply::of(ReleaseReply::Kind::Released));

        QVERIFY(!license->signedIn());
        QVERIFY(m_storage.stored.token.isEmpty());
        QVERIFY(!license->locked());
    }

    void reportsTheSwapLimit()
    {
        signedInWith(active());
        const auto license = make();
        m_server.replyLicense(licensed(active()));
        license->releaseThisComputer();
        m_server.replyRelease(ReleaseReply::of(ReleaseReply::Kind::ReleaseLimit, m_now.addDays(9)));
        QCOMPARE(license->problem(), LicenseController::Problem::ReleaseLimit);
        QCOMPARE(license->nextReleaseAt(), m_now.addDays(9));
        QVERIFY(license->signedIn());
    }

    void turningTheClockBackKeepsTheLicenseExpired()
    {
        signedInWith(m_signer.license(QStringLiteral("trial"), m_now, m_now.addDays(15), 30, false));
        m_storage.stored.highWater = m_now.addDays(20);
        const auto license = make();
        QCOMPARE(license->lockReason(), Lock::Expired);
        QVERIFY(license->clockBehind());
    }

    void refusesALicenseForAnotherComputer()
    {
        m_secrets.write(LicenseController::TokenKey, QStringLiteral("token"));
        const auto license = make();
        m_server.replyLicense(licensed(m_signer.license(QStringLiteral("active"), m_now, m_now.addDays(5), 30, true,
                                                        fingerprint('b'))));
        QVERIFY(license->locked());
        QCOMPARE(license->problem(), LicenseController::Problem::Offline);
    }

    void opensTheSubscriptionPageTheServerSent()
    {
        const auto license = make();
        license->openSubscription();
        emit license->login()->approved(QStringLiteral("token"));
        m_server.replyLicense(licensed(active()));
        license->openSubscription();
        QCOMPARE(m_opened, (QList<QUrl>{QUrl(QStringLiteral("https://conta.fourclip.test/assinatura")),
                                        QUrl(QStringLiteral("https://conta.fourclip.test/assinatura"))}));
    }
    void signsInAndActivatesFromTheAccountLink()
    {
        const auto license = make();
        QSignalSpy activation(license.get(), &LicenseController::activationRequested);

        QVERIFY(license->openSignInLink(QUrl(QStringLiteral("fourclip://signin?code=%1").arg(QString(64, QLatin1Char('a'))))));

        QCOMPARE(activation.size(), 1);
        QCOMPARE(m_server.calls, QStringList{QStringLiteral("redeem")});
        QCOMPARE(m_server.lastSignInCode, QString(64, QLatin1Char('a')));
        QCOMPARE(m_server.lastDeviceName, QStringLiteral("4clip · Mac da mídia"));
        std::exchange(m_server.pendingRedeem, {})(DevicePollReply::of(DevicePollReply::Status::Approved, QStringLiteral("token-link")));
        QCOMPARE(m_secrets.read(LicenseController::TokenKey), QStringLiteral("token-link"));
        // Registrar o computador é o pedido de licença de sempre (com o limite de computadores).
        QCOMPARE(m_server.calls.last(), QStringLiteral("license"));
        QCOMPARE(m_server.lastToken, QStringLiteral("token-link"));
        m_server.replyLicense(licensed(m_signer.license(QStringLiteral("trial"), m_now, m_now.addDays(15), 15, false)));
        QVERIFY(!license->locked());
    }

    void accountLinkStillRespectsTheOtherComputer()
    {
        const auto license = make();
        license->openSignInLink(QUrl(QStringLiteral("fourclip://signin?code=%1").arg(QString(64, QLatin1Char('b')))));
        std::exchange(m_server.pendingRedeem, {})(DevicePollReply::of(DevicePollReply::Status::Approved, QStringLiteral("token-link")));

        LicenseReply limit;
        limit.kind = LicenseReply::Kind::MachineLimit;
        limit.otherMachine = QStringLiteral("Igreja");
        m_server.replyLicense(limit);

        QCOMPARE(license->lockReason(), Lock::OtherComputer);
        QCOMPARE(license->otherComputer(), QStringLiteral("Igreja"));
    }

    void accountLinkNeverReplacesTheAccountInUse()
    {
        signedInWith(active());
        const auto license = make();
        m_server.calls.clear();

        QVERIFY(license->openSignInLink(QUrl(QStringLiteral("fourclip://signin?code=%1").arg(QString(64, QLatin1Char('c'))))));

        QVERIFY(m_server.calls.isEmpty());
        QCOMPARE(m_secrets.read(LicenseController::TokenKey), QStringLiteral("token-1"));
    }

    void otherLinksAreLeftForThePresetLink()
    {
        const auto license = make();
        QVERIFY(!license->openSignInLink(QUrl(QStringLiteral("fourclip://open?preset=Culto"))));
        QVERIFY(license->openSignInLink(QUrl(QStringLiteral("fourclip://signin?code=curto"))));
        QVERIFY(m_server.calls.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestLicenseController)
#include "tst_licensecontroller.moc"
