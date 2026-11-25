#include "RestartPolicy.h"

#include <QtTest>

using fourclip::RestartPolicy;

class TestRestartPolicy : public QObject
{
    Q_OBJECT

private slots:
    void threeCrashesRestart()
    {
        qint64 now = 0;
        RestartPolicy policy([&now] { return now; });
        QVERIFY(policy.crashed());
        QVERIFY(policy.crashed());
        QVERIFY(policy.crashed());
        QCOMPARE(policy.recentRestarts(), 3);
    }

    void fourthCrashInOneMinuteGivesUp()
    {
        qint64 now = 0;
        RestartPolicy policy([&now] { return now; });
        for (int i = 0; i < RestartPolicy::MaxRestarts; ++i) {
            now += 10'000;
            QVERIFY(policy.crashed());
        }
        now += 10'000;
        QVERIFY(!policy.crashed());
    }

    void oldCrashesLeaveTheWindow()
    {
        qint64 now = 0;
        RestartPolicy policy([&now] { return now; });
        QVERIFY(policy.crashed());
        QVERIFY(policy.crashed());
        QVERIFY(policy.crashed());
        now = RestartPolicy::WindowMs; // as três primeiras saem da janela
        QVERIFY(policy.crashed());
        QCOMPARE(policy.recentRestarts(), 1);
    }

    void resetForgetsCrashes()
    {
        RestartPolicy policy([] { return qint64(0); });
        for (int i = 0; i < RestartPolicy::MaxRestarts; ++i)
            policy.crashed();
        policy.reset();
        QCOMPARE(policy.recentRestarts(), 0);
        QVERIFY(policy.crashed());
    }
};

QTEST_GUILESS_MAIN(TestRestartPolicy)
#include "tst_ext_restartpolicy.moc"
