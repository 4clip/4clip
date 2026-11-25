#include "BibleSamples.h"
#include "VerseSearch.h"

#include <QTest>

using namespace fourclip::biblia;

namespace {

// Pacote com um livro e um capítulo de `count` versículos "palavra N" (o 3 vazio).
BiblePackage manyVerses(int count)
{
    QList<Verse> verses;
    for (int i = 1; i <= count; ++i)
        verses.append(Verse{i, i, i == 3 ? QString() : QStringLiteral("Palavra Ação %1").arg(i)});
    VersionInfo version;
    version.id = QStringLiteral("muitos");
    const QList<Book> books{Book{QStringLiteral("GEN"), QStringLiteral("Gênesis"), {1}}};
    BiblePackage::Chapters chapters;
    chapters.insert(1, verses);
    QHash<QString, BiblePackage::Chapters> byBook;
    byBook.insert(QStringLiteral("GEN"), chapters);
    return BiblePackage(version, books, byBook);
}

} // namespace

class VerseSearchTest : public QObject
{
    Q_OBJECT

private slots:
    void ignoresAccentsAndCase()
    {
        const VerseSearch search(samples::miniPackage());
        const SearchPage page = search.find(QStringLiteral("VERSICULO COMBINADO"));
        QCOMPARE(page.hits.size(), 1);
        QCOMPARE(page.hits.first(), (VerseHit{QStringLiteral("4MA"), 8, 28, 29}));
        QVERIFY(!page.hasMore);
        QCOMPARE(search.find(QStringLiteral("capítulo de teste")).hits.size(), 3); // Jó 1
    }

    void keepsPackageOrderAndSkipsBlanks()
    {
        const VerseSearch search(samples::miniPackage());
        const SearchPage page = search.find(QStringLiteral("teste"));
        QCOMPARE(page.hits.first().book, QStringLiteral("PSA"));
        QCOMPARE(page.hits.last().book, QStringLiteral("4MA"));
        for (const VerseHit &hit : page.hits)
            QVERIFY(!(hit.book == QStringLiteral("JHN") && hit.number == 17));
        QCOMPARE(search.size(), samples::miniPackage().verseCount());
    }

    void emptyQueryFindsNothing()
    {
        const VerseSearch search(samples::miniPackage());
        QVERIFY(search.find(QString()).hits.isEmpty());
        QVERIFY(search.find(QStringLiteral(" ,. ")).hits.isEmpty());
        QVERIFY(search.find(QStringLiteral("inexistente")).hits.isEmpty());
        QVERIFY(VerseSearch().find(QStringLiteral("teste")).hits.isEmpty());
    }

    void limitAndHasMore()
    {
        const VerseSearch search(manyVerses(150));
        const SearchPage page = search.find(QStringLiteral("acao"));
        QCOMPARE(page.hits.size(), VerseSearch::MaxResults);
        QVERIFY(page.hasMore);
        QCOMPARE(page.hits.at(2).number, 4); // o 3 está vazio
        const SearchPage few = search.find(QStringLiteral("palavra"), 5);
        QCOMPARE(few.hits.size(), 5);
        QVERIFY(few.hasMore);
        const SearchPage exact = VerseSearch(manyVerses(101)).find(QStringLiteral("palavra"));
        QCOMPARE(exact.hits.size(), 100); // 101 versículos, um vazio: cabem todos
        QVERIFY(!exact.hasMore);
    }
};

QTEST_GUILESS_MAIN(VerseSearchTest)
#include "tst_bb_versesearch.moc"
