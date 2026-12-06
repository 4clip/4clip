#include "StallTally.h"

#include <QTest>

using namespace fourclip;

// Vigia da interface (UiStallWatch): só travadas a partir do limite entram no relatório.
class TestStallTally : public QObject
{
    Q_OBJECT

private slots:
    void quietPeriodHasNoReport()
    {
        StallTally tally;
        tally.add(0);
        tally.add(StallTally::StallMs - 1);
        QVERIFY(!tally.take().has_value());
    }

    void reportsTheLongestAndHowMany()
    {
        StallTally tally;
        tally.add(StallTally::StallMs);
        tally.add(450);
        tally.add(20);
        const std::optional<StallTally::Report> report = tally.take();
        QVERIFY(report.has_value());
        QCOMPARE(report->longestMs, qint64(450));
        QCOMPARE(report->stalls, 2);
    }

    void eachReportStartsOver()
    {
        StallTally tally;
        tally.add(300);
        QVERIFY(tally.take().has_value());
        QVERIFY(!tally.take().has_value());
    }
};

QTEST_GUILESS_MAIN(TestStallTally)
#include "tst_stalltally.moc"
