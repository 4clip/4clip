#include "FakeEngine.h"
#include "ProgramLoudness.h"

#include <QSignalSpy>
#include <QTest>

#include <cmath>
#include <limits>

using namespace fourclip;
using fourclip::test::FakeEngine;

class TestProgramLoudness : public QObject
{
    Q_OBJECT

private slots:
    void startsSilent()
    {
        FakeEngine engine;
        ProgramLoudness loudness(&engine);
        QVERIFY(!loudness.hasSignal());
        QCOMPARE(loudness.range(), ProgramLoudness::Range::Silent);
        QCOMPARE(loudness.target(), -14.0);
    }

    void showsTheShortTermRoundedToOneDecimal()
    {
        FakeEngine engine;
        ProgramLoudness loudness(&engine);
        emit engine.programLoudness(-12.04, -14.23);
        QVERIFY(loudness.hasSignal());
        QCOMPARE(loudness.shortTerm(), -14.2);
        QCOMPARE(loudness.momentary(), -12.0);
    }

    void classifiesTheRanges_data()
    {
        QTest::addColumn<double>("lufs");
        QTest::addColumn<ProgramLoudness::Range>("range");
        QTest::newRow("silêncio") << -80.0 << ProgramLoudness::Range::Silent;
        QTest::newRow("-inf") << -std::numeric_limits<double>::infinity() << ProgramLoudness::Range::Silent;
        QTest::newRow("nan") << std::numeric_limits<double>::quiet_NaN() << ProgramLoudness::Range::Silent;
        QTest::newRow("baixo") << -26.0 << ProgramLoudness::Range::Low;
        QTest::newRow("limite baixo") << -20.0 << ProgramLoudness::Range::Good;
        QTest::newRow("alvo") << -14.0 << ProgramLoudness::Range::Good;
        QTest::newRow("limite alto") << -10.0 << ProgramLoudness::Range::Good;
        QTest::newRow("alto") << -8.5 << ProgramLoudness::Range::High;
    }

    void classifiesTheRanges()
    {
        QFETCH(double, lufs);
        QFETCH(ProgramLoudness::Range, range);
        FakeEngine engine;
        ProgramLoudness loudness(&engine);
        emit engine.programLoudness(lufs, lufs);
        QCOMPARE(loudness.range(), range);
        QCOMPARE(loudness.hasSignal(), range != ProgramLoudness::Range::Silent);
    }

    void notifiesOnlyWhenTheDisplayedValueChanges()
    {
        FakeEngine engine;
        ProgramLoudness loudness(&engine);
        QSignalSpy spy(&loudness, &ProgramLoudness::changed);

        emit engine.programLoudness(-14.0, -14.0);
        QCOMPARE(spy.count(), 1);
        emit engine.programLoudness(-14.01, -13.97); // mesmo número na tela
        QCOMPARE(spy.count(), 1);
        emit engine.programLoudness(-14.0, -14.3);
        QCOMPARE(spy.count(), 2);
    }

    void repeatedSilenceDoesNotNotify()
    {
        FakeEngine engine;
        ProgramLoudness loudness(&engine);
        QSignalSpy spy(&loudness, &ProgramLoudness::changed);

        emit engine.programLoudness(-std::numeric_limits<double>::infinity(), -90.0);
        emit engine.programLoudness(-75.0, std::numeric_limits<double>::quiet_NaN());
        QCOMPARE(spy.count(), 0);

        emit engine.programLoudness(-18.0, -18.0);
        emit engine.programLoudness(-std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity());
        QCOMPARE(spy.count(), 2);
        QVERIFY(!loudness.hasSignal());
    }
};

QTEST_GUILESS_MAIN(TestProgramLoudness)
#include "tst_programloudness.moc"
