// Vetores de teste de resources/js/lib/presentation.test.ts (Meu Hinário), mais verse/offset.
#include "Slides.h"

#include <QTest>

using namespace fourclip::meuhinario;

namespace {

QStringList texts(const QList<Slide> &slides)
{
    QStringList result;
    for (const Slide &slide : slides)
        result.append(slide.text);
    return result;
}

} // namespace

class SlidesTest : public QObject
{
    Q_OBJECT

private slots:
    // 'preserves stanza boundaries and chorus markers when splitting slides'
    void preservesStanzaBoundariesAndChorusMarkers()
    {
        const QList<Slide> expected {
            { QStringLiteral("Linha 1\nLinha 2"), false, false, 0, 0 },
            { QStringLiteral("Linha 3"), false, false, 0, 2 },
            { QStringLiteral("Refrão 1\nRefrão 2"), true, false, 1, 0 },
            { QString(), false, true, 2, 0 },
        };
        QCOMPARE(Slides::create(QStringLiteral("Linha 1\r\nLinha 2\r\nLinha 3\r\n\r\n*Refrão 1\r\nRefrão 2"), 2),
                 expected);
    }

    // 'ends each hymn in a collection with one blank slide'
    void endsEachHymnInCollectionWithOneBlankSlide()
    {
        const QList<Slide> slides = Slides::create(QStringLiteral("Primeiro hino\fSegundo hino"), 2);
        QCOMPARE(texts(slides), (QStringList { QStringLiteral("Primeiro hino"), QString(),
                                               QStringLiteral("Segundo hino"), QString() }));
        QCOMPARE(std::count_if(slides.cbegin(), slides.cend(), [](const Slide &slide) { return slide.end; }), 2);
        // A tela end conta como estrofe: a segunda música não repete o verse dela.
        QCOMPARE(slides.at(1).verse, 1);
        QCOMPARE(slides.at(2).verse, 2);
        QCOMPARE(slides.at(3).verse, 3);
    }

    // 'handles empty lyrics and invalid line counts safely'
    void handlesEmptyLyricsAndInvalidLineCounts()
    {
        QVERIFY(Slides::create(QStringLiteral(" \n\n "), 2).isEmpty());
        QCOMPARE(Slides::create(QStringLiteral("a\nb"), 0).size(), 3);
        QCOMPARE(Slides::clampIndex(100, 2), 1);
        QCOMPARE(Slides::clampIndex(-1, 2), 0);
        QCOMPARE(Slides::clampIndex(0, 0), -1);
    }

    void emptyLyricHasNoSlides()
    {
        QVERIFY(Slides::create(QString(), 2).isEmpty());
        QVERIFY(Slides::create(QStringLiteral("\f\f"), 2).isEmpty());
    }

    void clampsLinesPerSlideToSix()
    {
        const QString lyric = QStringLiteral("1\n2\n3\n4\n5\n6\n7\n8");
        const QList<Slide> slides = Slides::create(lyric, 99);
        QCOMPARE(texts(slides), (QStringList { QStringLiteral("1\n2\n3\n4\n5\n6"), QStringLiteral("7\n8"), QString() }));
        QCOMPARE(slides.at(1).offset, 6);
        QCOMPARE(Slides::create(lyric, -3).size(), 9);
    }

    void trimsLinesAndDropsEmptyOnes()
    {
        const QList<Slide> slides = Slides::create(QStringLiteral("  um  \n\t\n  dois\n"), 2);
        // "\n\t\n" é separador de estrofe (linha só com espaço/tab).
        QCOMPARE(texts(slides), (QStringList { QStringLiteral("um"), QStringLiteral("dois"), QString() }));
        QCOMPARE(slides.at(1).verse, 1);
    }

    void removesOnlyOneLeadingChorusMarker()
    {
        const QList<Slide> slides = Slides::create(QStringLiteral("**Glória\nA Deus\n\nVerso"), 4);
        QCOMPARE(slides.at(0).text, QStringLiteral("*Glória\nA Deus"));
        QVERIFY(slides.at(0).chorus);
        QVERIFY(!slides.at(1).chorus);
    }

    void keepsUnicode()
    {
        const QList<Slide> slides = Slides::create(QStringLiteral("Ó Jesus, ação de graças\n*Aleluia! 主"), 1);
        QCOMPARE(texts(slides), (QStringList { QStringLiteral("Ó Jesus, ação de graças"),
                                               QStringLiteral("Aleluia! 主"), QString() }));
        QVERIFY(slides.at(0).chorus);
        QCOMPARE(slides.at(1).offset, 1);
    }

    void countsVersesAcrossSongsAndSkipsEmptyBlocks()
    {
        const QList<Slide> slides = Slides::create(QStringLiteral("a\n\n \n\nb\fc"), 2);
        QCOMPARE(texts(slides), (QStringList { QStringLiteral("a"), QStringLiteral("b"), QString(),
                                               QStringLiteral("c"), QString() }));
        QList<int> verses;
        for (const Slide &slide : slides)
            verses.append(slide.verse);
        QCOMPARE(verses, (QList<int> { 0, 1, 2, 3, 4 }));
    }
};

QTEST_GUILESS_MAIN(SlidesTest)
#include "tst_mh_slides.moc"
