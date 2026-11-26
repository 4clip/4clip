#include "LicenseClock.h"
#include "LicenseDocument.h"
#include "LicenseGate.h"
#include "LicenseKeys.h"
#include "LicenseTestSupport.h"
#include "MachineIdentity.h"

#include <QTimeZone>
#include <QtTest>

using namespace fourclip;
using licensetest::fingerprint;

// Licença assinada (formato do 4clip-conta), regra de abertura sem rede e relógio confiável.
class TestLicenseDocument : public QObject
{
    Q_OBJECT

    licensetest::Signer m_signer;
    const QDateTime m_now = QDateTime(QDate(2026, 12, 1), QTime(12, 0), QTimeZone::UTC);

    std::optional<LicenseDocument> verify(const QByteArray &token) const
    {
        return LicenseDocument::verify(token, m_signer.keys());
    }

    LicenseVerdict verdictAt(const QByteArray &token, const QDateTime &when) const
    {
        return LicenseVerdict::of(verify(token), fingerprint(), when);
    }

private slots:
    void readsKeysFromTheBuildSpec()
    {
        const QString key = QString::fromLatin1(m_signer.pair.publicKey.toBase64());
        const LicenseKeys keys = LicenseKeys::parse(QStringLiteral("2026-11=%1; ruim=abc;=%1").arg(key));
        QCOMPARE(keys.publicKey(QStringLiteral("2026-11")), m_signer.pair.publicKey);
        QVERIFY(keys.publicKey(QStringLiteral("ruim")).isEmpty());
        QVERIFY(LicenseKeys::parse({}).isEmpty());
    }

    void verifiesTheServerFormat()
    {
        const auto document = verify(m_signer.license(QStringLiteral("trial"), m_now, m_now.addDays(15), 30, false));
        QVERIFY(document);
        QCOMPARE(document->access, LicenseDocument::Access::Trial);
        QCOMPARE(document->machine, fingerprint());
        QCOMPARE(document->until, m_now.addDays(15));
        QCOMPARE(document->expiresAt, m_now.addDays(15));
        QCOMPARE(document->issuedAt, m_now);
        QCOMPARE(document->plan, QStringLiteral("monthly"));
    }

    void refusesTamperedOrUnknownLicenses()
    {
        QByteArray token = m_signer.license(QStringLiteral("active"), m_now, m_now.addDays(3), 30, true);
        QVERIFY(verify(token));

        QByteArray tampered = token;
        tampered[5] = tampered[5] == 'A' ? 'B' : 'A';
        QVERIFY(!verify(tampered));
        QVERIFY(!LicenseDocument::verify(token, licensetest::Signer().keys()));
        QVERIFY(!verify(m_signer.sign({{QStringLiteral("kid"), QStringLiteral("outra")}})));
        QVERIFY(!verify(m_signer.sign({{QStringLiteral("v"), 2}, {QStringLiteral("state"), QStringLiteral("active")}})));
        QVERIFY(!verify("sem-ponto"));
    }

    void opensATrialAndWarnsInItsLastWeek()
    {
        const QByteArray trial = m_signer.license(QStringLiteral("trial"), m_now, m_now.addDays(15), 30, false);
        QCOMPARE(verdictAt(trial, m_now).gate, LicenseVerdict::Gate::Open);
        QCOMPARE(verdictAt(trial, m_now).warning, LicenseVerdict::Warning::None);
        QCOMPARE(verdictAt(trial, m_now.addDays(10)).warning, LicenseVerdict::Warning::EndingSoon);
        QCOMPARE(verdictAt(trial, m_now.addDays(10)).daysLeft, 5);
        QCOMPARE(verdictAt(trial, m_now.addDays(15)).gate, LicenseVerdict::Gate::Expired);
    }

    void keepsAPayingChurchOpenOfflineForThirtyDays()
    {
        const QByteArray active = m_signer.license(QStringLiteral("active"), m_now, m_now.addDays(5), 30, true);
        QCOMPARE(verdictAt(active, m_now.addDays(20)).gate, LicenseVerdict::Gate::Open);
        QCOMPARE(verdictAt(active, m_now.addDays(20)).warning, LicenseVerdict::Warning::None);
        QCOMPARE(verdictAt(active, m_now.addDays(25)).warning, LicenseVerdict::Warning::ConnectSoon);
        QCOMPARE(verdictAt(active, m_now.addDays(30)).gate, LicenseVerdict::Gate::NeedsInternet);
    }

    void warnsDuringGraceAndClosesAfterIt()
    {
        const QByteArray grace = m_signer.license(QStringLiteral("grace"), m_now, m_now.addDays(4), 30, false);
        QCOMPARE(verdictAt(grace, m_now).warning, LicenseVerdict::Warning::PaymentPending);
        QCOMPARE(verdictAt(grace, m_now).daysLeft, 4);
        QCOMPARE(verdictAt(grace, m_now.addDays(4)).gate, LicenseVerdict::Gate::Expired);
    }

    void closesExpiredLicensesAndOtherComputers()
    {
        const QByteArray expired = m_signer.license(QStringLiteral("expired"), m_now, {}, 0, false);
        QCOMPARE(verdictAt(expired, m_now).gate, LicenseVerdict::Gate::Expired);
        const QByteArray other = m_signer.license(QStringLiteral("active"), m_now, m_now.addDays(5), 30, true, fingerprint('b'));
        QCOMPARE(verdictAt(other, m_now).gate, LicenseVerdict::Gate::NoLicense);
        QCOMPARE(LicenseVerdict::of(std::nullopt, fingerprint(), m_now).gate, LicenseVerdict::Gate::NoLicense);
    }

    void turningTheClockBackDoesNotExtendTheLicense()
    {
        QDateTime system = m_now;
        LicenseClock clock([&system]() { return system; });
        clock.observe(m_now.addDays(10));
        QCOMPARE(clock.now(), m_now.addDays(10));
        QVERIFY(clock.systemClockBehind());

        system = m_now.addDays(12);
        QCOMPARE(clock.now(), m_now.addDays(12));
        QVERIFY(!clock.systemClockBehind());
        clock.observe(m_now);
        QCOMPARE(clock.highWater(), m_now.addDays(10));
    }

    void hashesTheMachineIdentifier()
    {
        const QString hash = MachineIdentity::fingerprintOf("id-do-sistema");
        QCOMPARE(hash.size(), 64);
        QVERIFY(!hash.contains(QStringLiteral("id-do-sistema")));
        QCOMPARE(hash, MachineIdentity::fingerprintOf("id-do-sistema"));
        QVERIFY(hash != MachineIdentity::fingerprintOf("outro"));
    }
};

QTEST_GUILESS_MAIN(TestLicenseDocument)
#include "tst_licensedocument.moc"
