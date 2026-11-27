#include "Presentation.h"

#include <QTest>

using namespace fourclip::meuhinario;

namespace {

// Estrofe 0 com 4 linhas, refrão (estrofe 1) com 2: com 2 linhas por tela são 4 telas + end;
// com 4 linhas por tela, 2 telas + end.
Hymn sampleHymn(int id = 15)
{
    Hymn hymn;
    hymn.id = id;
    hymn.name = QStringLiteral("Hino");
    hymn.lyric = QStringLiteral("L1\nL2\nL3\nL4\n\n*R1\nR2\nR3\nR4\nR5");
    return hymn;
}

constexpr int Camera = 2;
constexpr int Screen = 4;

} // namespace

class PresentationTest : public QObject
{
    Q_OBJECT

private slots:
    void setHymnStartsAtFirstSlide()
    {
        Presentation presentation;
        presentation.jumpTo(1, 2);
        presentation.setHymn(sampleHymn());
        QCOMPARE(presentation.slideIndex(Camera), 0);
        QCOMPARE(presentation.currentSlide(Camera).text, QStringLiteral("L1\nL2"));
        QCOMPARE(presentation.slideCount(Camera), 6);
        QCOMPARE(presentation.slideCount(Screen), 4);
        QCOMPARE(presentation.slides(Screen).first().text, QStringLiteral("L1\nL2\nL3\nL4"));
    }

    void startHymnAtValidAndInvalidVerse()
    {
        Presentation presentation;
        QCOMPARE(presentation.startHymnAt(sampleHymn(), 1), 1); // o refrão
        QVERIFY(presentation.visible());
        QCOMPARE(presentation.offset(), 0);
        QCOMPARE(presentation.currentSlide(Camera).text, QStringLiteral("R1\nR2"));

        for (int invalid : {2, 9, -3}) { // 2 é a tela final
            Presentation other;
            other.jumpTo(1, 1);
            QCOMPARE(other.startHymnAt(sampleHymn(), invalid), 0);
            QCOMPARE(other.offset(), 0);
            QVERIFY(other.visible());
        }
    }

    // A tela final é a mesma em qualquer número de linhas por tela.
    void finalScreenInAnyLinesPerSlide()
    {
        Presentation presentation;
        QVERIFY(!presentation.atFinalScreen()); // sem hino
        presentation.setHymn(sampleHymn());
        QVERIFY(!presentation.atFinalScreen());
        while (presentation.step(+1, Screen)) {
        }
        QVERIFY(presentation.atFinalScreen());
        QVERIFY(presentation.currentSlide(Camera).end);
        QVERIFY(presentation.step(-1, Camera));
        QVERIFY(!presentation.atFinalScreen());
    }

    void stepStopsAtStart()
    {
        Presentation presentation;
        presentation.setHymn(sampleHymn());
        QVERIFY(!presentation.step(-1, Camera));
        QCOMPARE(presentation.slideIndex(Camera), 0);
    }

    void stepGoesToEndSlideAndStopsThere()
    {
        Presentation presentation;
        presentation.setHymn(sampleHymn());
        for (int i = 0; i < 3; ++i)
            QVERIFY(presentation.step(+1, Screen));
        QVERIFY(presentation.currentSlide(Screen).end);
        QVERIFY(presentation.currentSlide(Screen).text.isEmpty());
        QVERIFY(!presentation.step(+1, Screen));
        QVERIFY(presentation.currentSlide(Camera).end);
        QVERIFY(presentation.step(-1, Screen));
        QCOMPARE(presentation.currentSlide(Screen).text, QStringLiteral("R5"));
    }

    // As setas ‹ › habilitadas: nas pontas não, sem hino não, com a letra oculta sempre (mostra).
    void canStepFollowsTheEnds()
    {
        Presentation presentation;
        QVERIFY(!presentation.canStep(+1, Camera)); // sem hino
        presentation.startHymn(sampleHymn());
        QVERIFY(!presentation.canStep(-1, Camera));
        QVERIFY(presentation.canStep(+1, Camera));
        while (presentation.step(+1, Camera)) {
        }
        QVERIFY(presentation.canStep(-1, Camera));
        QVERIFY(!presentation.canStep(+1, Camera)); // tela final
        presentation.setVisible(false);
        QVERIFY(presentation.canStep(+1, Camera)); // a seta mostra a letra de novo
    }

    void twoLineCountsStayOnTheSameVerse()
    {
        Presentation presentation;
        presentation.setHymn(sampleHymn());
        QVERIFY(presentation.step(+1, Camera)); // câmera: L3/L4
        QCOMPARE(presentation.currentSlide(Camera).text, QStringLiteral("L3\nL4"));
        QCOMPARE(presentation.slideIndex(Screen), 0); // telão continua em L1–L4
        QCOMPARE(presentation.currentSlide(Screen).verse, presentation.currentSlide(Camera).verse);

        QVERIFY(presentation.step(+1, Screen)); // telão vai ao refrão: R1–R4
        QCOMPARE(presentation.currentSlide(Camera).text, QStringLiteral("R1\nR2"));
        QVERIFY(presentation.currentSlide(Camera).chorus);

        QVERIFY(presentation.step(+1, Camera));
        QVERIFY(presentation.step(+1, Camera)); // câmera: R5 (offset 4)
        QCOMPARE(presentation.currentSlide(Camera).text, QStringLiteral("R5"));
        QCOMPARE(presentation.currentSlide(Screen).text, QStringLiteral("R5"));
        QCOMPARE(presentation.slideIndex(Screen), 2);
    }

    void jumpToUsesSlideContainingTheLine()
    {
        Presentation presentation;
        presentation.setHymn(sampleHymn());
        presentation.jumpTo(1, 3);
        QCOMPARE(presentation.currentSlide(Screen).text, QStringLiteral("R1\nR2\nR3\nR4"));
        QCOMPARE(presentation.currentSlide(Camera).text, QStringLiteral("R3\nR4"));
        presentation.jumpTo(99, 0);
        QVERIFY(presentation.currentSlide(Camera).end);
        presentation.first();
        QCOMPARE(presentation.slideIndex(Screen), 0);
    }

    void hymnWithoutLyricHasNoSlides()
    {
        Presentation presentation;
        QCOMPARE(presentation.slideIndex(Camera), -1);
        QCOMPARE(presentation.slideCount(Camera), 0);
        QVERIFY(presentation.currentSlide(Camera).end);
        QVERIFY(!presentation.step(+1, Camera));
    }

    void updateHymnKeepsPositionForSameId()
    {
        Presentation presentation;
        presentation.setHymn(sampleHymn());
        presentation.jumpTo(1, 2);
        Hymn edited = sampleHymn();
        edited.name = QStringLiteral("Editado");
        presentation.updateHymn(edited);
        QCOMPARE(presentation.verse(), 1);
        QCOMPARE(presentation.hymn().name, QStringLiteral("Editado"));
        presentation.updateHymn(sampleHymn(16));
        QCOMPARE(presentation.verse(), 0);
        QCOMPARE(presentation.hymn().id, 16);
    }

    void visibility()
    {
        Presentation presentation;
        QVERIFY(!presentation.visible());
        presentation.setVisible(true);
        QVERIFY(presentation.visible());
    }

    void queueAvoidsDuplicatesAndInvalidIds()
    {
        Presentation presentation;
        QVERIFY(presentation.enqueue(3));
        QVERIFY(!presentation.enqueue(3));
        QVERIFY(!presentation.enqueue(0));
        QVERIFY(presentation.enqueue(7));
        QCOMPARE(presentation.queue(), (QList<int> { 3, 7 }));
        presentation.setQueue({ 1, 1, 2, -4 });
        QCOMPARE(presentation.queue(), (QList<int> { 1, 2 }));
    }

    void removeKeepsCurrentHymn()
    {
        Presentation presentation;
        presentation.setQueue({ 10, 15, 20 });
        presentation.setHymn(sampleHymn(15));
        QVERIFY(!presentation.remove(1));
        QVERIFY(!presentation.remove(5));
        QVERIFY(presentation.remove(0));
        QCOMPARE(presentation.queue(), (QList<int> { 15, 20 }));
    }

    void moveReordersQueue()
    {
        Presentation presentation;
        presentation.setQueue({ 1, 2, 3 });
        QVERIFY(presentation.move(0, 2));
        QCOMPARE(presentation.queue(), (QList<int> { 2, 3, 1 }));
        QVERIFY(!presentation.move(0, 3));
        QVERIFY(!presentation.move(1, 1));
    }

    void neighbourFollowsQueueFromCurrentHymn()
    {
        Presentation presentation;
        presentation.setQueue({ 10, 15, 20 });
        QCOMPARE(presentation.neighbour(+1), 0); // sem hino atual
        presentation.setHymn(sampleHymn(15));
        QCOMPARE(presentation.neighbour(+1), 20);
        QCOMPARE(presentation.neighbour(-1), 10);
        presentation.setHymn(sampleHymn(20));
        QCOMPARE(presentation.neighbour(+1), 0);
        presentation.setHymn(sampleHymn(99)); // fora da fila
        QCOMPARE(presentation.neighbour(-1), 0);
    }

    void mapRoundTrip()
    {
        Presentation presentation;
        presentation.setHymn(sampleHymn());
        presentation.jumpTo(1, 2);
        presentation.setVisible(true);
        presentation.setQueue({ 15, 22 });
        const QVariantMap map = presentation.toMap();
        QCOMPARE(map.value(QStringLiteral("hymnId")).toInt(), 15);
        QVERIFY(!map.contains(QStringLiteral("lyric")));

        Presentation restored = Presentation::fromMap(map);
        QCOMPARE(restored.hymn().id, 15);
        QVERIFY(restored.hymn().lyric.isEmpty());
        QCOMPARE(restored.verse(), 1);
        QCOMPARE(restored.offset(), 2);
        QVERIFY(restored.visible());
        QCOMPARE(restored.queue(), (QList<int> { 15, 22 }));
        restored.updateHymn(sampleHymn());
        QCOMPARE(restored.currentSlide(Camera).text, QStringLiteral("R3\nR4"));
        QCOMPARE(restored.toMap(), map);
    }

    void fromMapToleratesGarbage()
    {
        const Presentation restored = Presentation::fromMap({ { QStringLiteral("verse"), -5 } });
        QCOMPARE(restored.hymn().id, 0);
        QCOMPARE(restored.verse(), 0);
        QVERIFY(restored.queue().isEmpty());
    }
};

QTEST_GUILESS_MAIN(PresentationTest)
#include "tst_mh_presentation.moc"
