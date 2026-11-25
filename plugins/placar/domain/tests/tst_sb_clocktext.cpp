#include "ClockText.h"

#include <QTest>

using namespace fourclip::placar;

// Texto do relógio: m:ss, minutos sem limite, segundos truncados; leitura de "m:ss" e segundos.
class TestClockText : public QObject
{
    Q_OBJECT

private slots:
    void formatsMinutesAndSeconds()
    {
        QCOMPARE(ClockText::of(0), QStringLiteral("0:00"));
        QCOMPARE(ClockText::of(7000), QStringLiteral("0:07"));
        QCOMPARE(ClockText::of(545000), QStringLiteral("9:05"));
        QCOMPARE(ClockText::of(2700000), QStringLiteral("45:00"));
        QCOMPARE(ClockText::of(6133000), QStringLiteral("102:13"));
    }

    void truncatesSecondsAndClampsNegatives()
    {
        QCOMPARE(ClockText::of(59999), QStringLiteral("0:59"));
        QCOMPARE(ClockText::of(-5000), QStringLiteral("0:00"));
    }

    void parsesMinutesAndSecondsOrPlainSeconds()
    {
        QCOMPARE(ClockText::parse(QStringLiteral("32:10")), std::optional<qint64>(1930000));
        QCOMPARE(ClockText::parse(QStringLiteral("1930")), std::optional<qint64>(1930000));
        QCOMPARE(ClockText::parse(QStringLiteral(" 9:05 ")), std::optional<qint64>(545000));
        QCOMPARE(ClockText::parse(QStringLiteral("0:00")), std::optional<qint64>(0));
    }

    void rejectsInvalidText()
    {
        QVERIFY(!ClockText::parse(QStringLiteral("9:5")).has_value());
        QVERIFY(!ClockText::parse(QStringLiteral("9:60")).has_value());
        QVERIFY(!ClockText::parse(QStringLiteral("abc")).has_value());
        QVERIFY(!ClockText::parse(QString()).has_value());
        QVERIFY(!ClockText::parse(QStringLiteral("-5")).has_value());
        QVERIFY(!ClockText::parse(QStringLiteral("1:2:3")).has_value());
    }
};

QTEST_GUILESS_MAIN(TestClockText)
#include "tst_sb_clocktext.moc"
