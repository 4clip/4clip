#include "BookNames.h"
#include "ReferenceFormat.h"
#include "ScreenText.h"

#include <QTest>

using namespace fourclip::biblia;

class FormatTest : public QObject
{
    Q_OBJECT

private slots:
    void fullReference()
    {
        QCOMPARE(ReferenceFormat::full(QStringLiteral("Salmos"), 23, 1, 1), QStringLiteral("Salmos 23:1"));
        QCOMPARE(ReferenceFormat::full(QStringLiteral("Salmos"), 23, 1, 3), QStringLiteral("Salmos 23:1–3"));
        QCOMPARE(ReferenceFormat::full(QStringLiteral("4 Macabeus"), 8, 28, 29), QStringLiteral("4 Macabeus 8:28–29"));
        QCOMPARE(ReferenceFormat::full(QStringLiteral("Salmos"), 23, 0, 0), QStringLiteral("Salmos 23"));
    }

    void withVersionAndCompact()
    {
        QCOMPARE(ReferenceFormat::withVersion(QStringLiteral("Salmos 23:1"), QStringLiteral("BPM")),
            QStringLiteral("Salmos 23:1 · BPM"));
        QCOMPARE(ReferenceFormat::withVersion(QStringLiteral("Salmos 23:1"), QString()), QStringLiteral("Salmos 23:1"));
        QCOMPARE(ReferenceFormat::compact(QStringLiteral("Sl"), 23, 1, 3), QStringLiteral("Sl 23:1–3"));
        QCOMPARE(ReferenceFormat::compact(QStringLiteral("Jo"), 3, 16, 16), QStringLiteral("Jo 3:16"));
    }

    void bookAbbreviations()
    {
        QCOMPARE(BookNames::abbreviationOf(QStringLiteral("JOB")), QStringLiteral("Jó"));
        QCOMPARE(BookNames::abbreviationOf(QStringLiteral("JHN")), QStringLiteral("Jo"));
        QCOMPARE(BookNames::abbreviationOf(QStringLiteral("1CO")), QStringLiteral("1Co"));
        QCOMPARE(BookNames::abbreviationOf(QStringLiteral("4MA")), QString());
        QCOMPARE(BookNames::abbreviation(Book{QStringLiteral("4MA"), QStringLiteral("4 Macabeus"), {8}}),
            QStringLiteral("4 Macabeus"));
    }

    void referenceOnTop()
    {
        const BibleScreen screen{QStringLiteral("1 [a]"), QStringLiteral("[a]"), 1, 1, 0, 1};
        const ScreenText text = ScreenText::of(screen, QStringLiteral("Salmos"), 23, QStringLiteral("BT"), DisplayStyle());
        QCOMPARE(text.text, QStringLiteral("Salmos 23:1\n\n1 [a]"));
        QVERIFY(text.reference.isEmpty());
    }

    void referenceAtTheBottomWithVersion()
    {
        DisplayStyle style;
        style.reference = DisplayStyle::ReferencePlace::Bottom;
        style.showVersion = true;
        const BibleScreen screen{QStringLiteral("1 [a] 2 [b]"), QStringLiteral("[a][b]"), 1, 2, 0, 1};
        const ScreenText text = ScreenText::of(screen, QStringLiteral("Salmos"), 23, QStringLiteral("BT"), style);
        QCOMPARE(text.text, QStringLiteral("1 [a] 2 [b]"));
        QCOMPARE(text.reference, QStringLiteral("Salmos 23:1–2 · BT"));
    }

    void splitVerseShowsThePart()
    {
        DisplayStyle style;
        style.reference = DisplayStyle::ReferencePlace::Bottom;
        const BibleScreen second{QStringLiteral("4 fim"), QStringLiteral("fim"), 4, 4, 1, 2};
        QCOMPARE(ScreenText::of(second, QStringLiteral("Salmos"), 23, QStringLiteral("BT"), style).reference,
            QStringLiteral("Salmos 23:4 · 2/2"));
        style.showVersion = true;
        QCOMPARE(ScreenText::of(second, QStringLiteral("Salmos"), 23, QStringLiteral("BT"), style).reference,
            QStringLiteral("Salmos 23:4 · BT · 2/2"));
        const BibleScreen combined{QStringLiteral("28–29 x"), QStringLiteral("x"), 28, 29, 0, 1};
        QCOMPARE(ScreenText::of(combined, QStringLiteral("4 Macabeus"), 8, QString(), style).reference,
            QStringLiteral("4 Macabeus 8:28–29"));
    }
};

QTEST_GUILESS_MAIN(FormatTest)
#include "tst_bb_format.moc"
