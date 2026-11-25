#include "BibleSamples.h"
#include "BibleSlides.h"

#include <QTest>

using namespace fourclip::biblia;

namespace {

qsizetype codePoints(const QString &text)
{
    return text.toUcs4().size();
}

QString joinedText(const QList<Verse> &verses)
{
    QString text;
    for (const Verse &verse : verses)
        text += verse.text;
    return text;
}

QString joinedSource(const QList<BibleScreen> &screens)
{
    QString text;
    for (const BibleScreen &screen : screens)
        text += screen.sourceText;
    return text;
}

QList<Verse> psalm()
{
    return samples::miniPackage().chapter(QStringLiteral("PSA"), 23);
}

QList<Verse> john()
{
    return samples::miniPackage().chapter(QStringLiteral("JHN"), 3);
}

} // namespace

class SlidesTest : public QObject
{
    Q_OBJECT

private slots:
    // Vetor do bible.test.ts: "preserves every character and number through chapter pagination".
    void splitPreservesEveryCharacterForOneToFourLines()
    {
        for (int lines = 1; lines <= 4; ++lines) {
            const int budget = BibleSlides::CharsPerLine * lines;
            for (const Verse &verse : psalm() + john()) {
                const QStringList pieces = BibleSlides::splitText(verse.text, budget);
                QCOMPARE(pieces.join(QString()), verse.text);
                for (const QString &piece : pieces)
                    QVERIFY(codePoints(piece) <= budget);
            }
        }
    }

    // Vetor do bible.test.ts: "preserves punctuation, emoji, whitespace and splits long words safely".
    void splitKeepsEmojiWhitespaceAndLongWords()
    {
        const QString text = QStringLiteral("  “á😀”\n") + QString(200, QLatin1Char('x')) + QStringLiteral("  fim ");
        const QStringList pieces = BibleSlides::splitText(text, BibleSlides::CharsPerLine);
        QCOMPARE(pieces.join(QString()), text);
        for (const QString &piece : pieces) {
            QVERIFY(codePoints(piece) <= BibleSlides::CharsPerLine);
            QVERIFY(!piece.isEmpty() && !piece.front().isLowSurrogate()); // emoji nunca é cortado ao meio
        }
        QVERIFY(BibleSlides::splitText(QString(), 55).isEmpty());
        QCOMPARE(BibleSlides::splitText(QStringLiteral("curto"), 55), QStringList{QStringLiteral("curto")});
    }

    void splitCutsAtTheLastSpaceInTheSecondHalf()
    {
        const QString text = QStringLiteral("aaaa bbbb cccc");
        QCOMPARE(BibleSlides::splitText(text, 10), (QStringList{QStringLiteral("aaaa bbbb "), QStringLiteral("cccc")}));
        // Espaço só na primeira metade: corta no orçamento.
        QCOMPARE(BibleSlides::splitText(QStringLiteral("a bbbbbbbbbbbb"), 10),
            (QStringList{QStringLiteral("a bbbbbbbb"), QStringLiteral("bbbb")}));
    }

    void oneVersePerScreenSplitsLongVerses()
    {
        const QList<BibleScreen> screens = BibleSlides::create(psalm(), true, true);
        QCOMPARE(screens.size(), 7); // 5 versículos curtos + o 4 em duas telas
        QCOMPARE(joinedSource(screens), joinedText(psalm()));
        QCOMPARE(screens.at(3).firstVerse, 4);
        QCOMPARE(screens.at(3).part, 0);
        QCOMPARE(screens.at(3).parts, 2);
        QCOMPARE(screens.at(4).part, 1);
        QVERIFY(screens.at(4).body.startsWith(QStringLiteral("4 ")));
        QCOMPARE(screens.at(0).body, QStringLiteral("1 ") + psalm().at(0).text);
        for (const BibleScreen &screen : screens)
            QVERIFY(codePoints(screen.sourceText) <= BibleSlides::Budget);
    }

    void splitOffKeepsTheVerseWhole()
    {
        const QList<BibleScreen> screens = BibleSlides::create(psalm(), false, true);
        QCOMPARE(screens.size(), 6);
        QCOMPARE(screens.at(3).sourceText, psalm().at(3).text);
        QCOMPARE(screens.at(3).parts, 1);
    }

    void blankRecordsDoNotBecomeScreens()
    {
        const QList<BibleScreen> screens = BibleSlides::create(john(), true, true);
        QCOMPARE(screens.size(), 35);
        for (const BibleScreen &screen : screens)
            QVERIFY(screen.firstVerse != 17);
        QCOMPARE(joinedSource(screens), joinedText(john()));
    }

    void oneVerseOffJoinsWholeVerses()
    {
        const QList<BibleScreen> screens = BibleSlides::create(john(), true, false);
        QVERIFY(screens.size() < 35);
        QCOMPARE(screens.first().firstVerse, 1);
        QCOMPARE(screens.first().lastVerse, 5); // 5 × 31 caracteres cabem em 165; 6 não
        QVERIFY(screens.first().body.startsWith(QStringLiteral("1 [Texto 1]")));
        QVERIFY(screens.first().body.contains(QStringLiteral(" 2 [Texto 2]")));
        QCOMPARE(joinedSource(screens), joinedText(john()));
        int expectedFirst = 1;
        for (const BibleScreen &screen : screens) {
            QVERIFY(codePoints(screen.sourceText) <= BibleSlides::Budget);
            QVERIFY(screen.firstVerse >= expectedFirst);
            expectedFirst = screen.lastVerse + 1;
        }
        QCOMPARE(screens.last().lastVerse, 36);
    }

    void longVerseStaysAloneWhenJoining()
    {
        const QList<BibleScreen> screens = BibleSlides::create(psalm(), true, false);
        QCOMPARE(screens.size(), 4); // 1–3, 4 (parte 1), 4 (parte 2), 5–6
        QCOMPARE(screens.at(0).lastVerse, 3);
        QCOMPARE(screens.at(1).parts, 2);
        QCOMPARE(screens.at(2).part, 1);
        QCOMPARE(screens.at(3).firstVerse, 5);
        QCOMPARE(screens.at(3).lastVerse, 6);
        QCOMPARE(BibleSlides::create(psalm(), false, false).size(), 3); // o 4 inteiro, sozinho
    }

    void combinedVerseLabel()
    {
        const QList<BibleScreen> screens = BibleSlides::create(samples::miniPackage().chapter(QStringLiteral("4MA"), 8), true, true);
        QCOMPARE(screens.size(), 3);
        QVERIFY(screens.at(1).body.startsWith(QStringLiteral("28–29 ")));
        QCOMPARE(screens.at(1).firstVerse, 28);
        QCOMPARE(screens.at(1).lastVerse, 29);
    }
};

QTEST_GUILESS_MAIN(SlidesTest)
#include "tst_bb_slides.moc"
