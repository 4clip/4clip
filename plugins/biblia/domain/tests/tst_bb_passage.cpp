#include "BibleSamples.h"
#include "Passage.h"
#include "PassageRules.h"

#include <QTest>

using namespace fourclip::biblia;

namespace {

using Range = std::optional<std::pair<int, int>>;

QList<Verse> chapterOf(const QString &book, int chapter)
{
    return samples::miniPackage().chapter(book, chapter);
}

Range range(int start, int end)
{
    return std::pair(start, end);
}

} // namespace

class PassageTest : public QObject
{
    Q_OBJECT

private slots:
    void selectsOneVerseAndRanges()
    {
        const QList<Verse> john = chapterOf(QStringLiteral("JHN"), 3);
        const auto one = PassageRules::select(john, 16, 16);
        QVERIFY(one);
        QCOMPARE(one->size(), 1);
        QCOMPARE(one->first().number, 16);
        const auto many = PassageRules::select(john, 14, 16);
        QVERIFY(many);
        QCOMPARE(many->size(), 3);
    }

    void selectKeepsBlankRecordsInsideTheRange()
    {
        const auto selected = PassageRules::select(chapterOf(QStringLiteral("JHN"), 3), 16, 18);
        QVERIFY(selected);
        QCOMPARE(selected->size(), 3);
        QVERIFY(selected->at(1).isBlank());
    }

    void selectRejectsWhatTheServerRejects()
    {
        const QList<Verse> john = chapterOf(QStringLiteral("JHN"), 3);
        QVERIFY(!PassageRules::select(john, 18, 16));  // início depois do fim
        QVERIFY(!PassageRules::select(john, 16, 999)); // fora do capítulo
        QVERIFY(!PassageRules::select(john, 17, 18));  // borda sem texto
        QVERIFY(!PassageRules::select(john, 16, 17));
        const QList<Verse> maccabees = chapterOf(QStringLiteral("4MA"), 8);
        QVERIFY(!PassageRules::select(maccabees, 28, 28)); // divide o 28–29
        QVERIFY(!PassageRules::select(maccabees, 29, 30));
        const auto combined = PassageRules::select(maccabees, 28, 29);
        QVERIFY(combined);
        QCOMPARE(combined->size(), 1);
    }

    void snapFitsCombinedVerses()
    {
        const QList<Verse> maccabees = chapterOf(QStringLiteral("4MA"), 8);
        QCOMPARE(PassageRules::snap(maccabees, 28, 28), range(28, 29));
        QCOMPARE(PassageRules::snap(maccabees, 29, 29), range(28, 29));
        QCOMPARE(PassageRules::snap(maccabees, 27, 28), range(27, 29));
        QCOMPARE(PassageRules::snap(maccabees, 29, 30), range(28, 30));
    }

    void snapWalksBlankBordersInward()
    {
        const QList<Verse> john = chapterOf(QStringLiteral("JHN"), 3);
        QCOMPARE(PassageRules::snap(john, 16, 17), range(16, 16));
        QCOMPARE(PassageRules::snap(john, 17, 18), range(18, 18));
        QCOMPARE(PassageRules::snap(john, 16, 999), range(16, 36));
        QCOMPARE(PassageRules::snap(john, 17, 17), Range());
        QCOMPARE(PassageRules::snap(john, 5, 4), Range());
        QCOMPARE(PassageRules::snap(john, 40, 50), Range());
        // O que snap devolve, select aceita.
        const auto snapped = PassageRules::snap(john, 17, 18);
        QVERIFY(PassageRules::select(john, snapped->first, snapped->second));
    }

    void wholeChapter()
    {
        QCOMPARE(PassageRules::wholeChapter(chapterOf(QStringLiteral("PSA"), 23)), range(1, 6));
        QCOMPARE(PassageRules::wholeChapter(chapterOf(QStringLiteral("4MA"), 8)), range(27, 30));
        QCOMPARE(PassageRules::wholeChapter({}), Range());
        const QList<Verse> blank{{1, 1, QStringLiteral(" ")}, {2, 2, QString()}};
        QCOMPARE(PassageRules::wholeChapter(blank), Range());
    }

    void passageMapRoundTrip()
    {
        const Passage passage{QStringLiteral("mini"), QStringLiteral("PSA"), 23, 1, 3};
        QVERIFY(passage.isValid());
        QCOMPARE(Passage::fromMap(passage.toMap()), passage);
        QCOMPARE(passage.toMap().value(QStringLiteral("book")).toString(), QStringLiteral("PSA"));
        QVERIFY(!Passage::fromMap({}).isValid());
        QVERIFY(!(Passage{QStringLiteral("mini"), QStringLiteral("PSA"), 23, 3, 1}).isValid());
    }
};

QTEST_GUILESS_MAIN(PassageTest)
#include "tst_bb_passage.moc"
