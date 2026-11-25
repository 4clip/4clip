#include "BibleReading.h"
#include "BibleSamples.h"

#include <QTest>

using namespace fourclip::biblia;

namespace {

const QString Mini = QStringLiteral("mini");

Passage psalm23()
{
    return {Mini, QStringLiteral("PSA"), 23, 1, 6};
}

Passage john3()
{
    return {Mini, QStringLiteral("JHN"), 3, 16, 18};
}

// Telas de uma passagem do pacote mini num estilo (um versículo por tela ou juntando).
QList<BibleScreen> screensOf(const Passage &passage, bool oneVerse)
{
    QList<Verse> verses;
    for (const Verse &verse : samples::miniPackage().chapter(passage.book, passage.chapter)) {
        if (verse.number >= passage.start && verse.end <= passage.end)
            verses.append(verse);
    }
    return BibleSlides::create(verses, true, oneVerse);
}

} // namespace

class ReadingTest : public QObject
{
    Q_OBJECT

private slots:
    void openGoesToTheStartAndQueues()
    {
        BibleReading reading;
        QVERIFY(reading.open(psalm23(), true));
        QCOMPARE(reading.passage(), psalm23());
        QCOMPARE(reading.verse(), 1);
        QCOMPARE(reading.part(), 0);
        QVERIFY(reading.visible());
        QCOMPARE(reading.queue().items(), QList<Passage>{psalm23()});
        QVERIFY(!reading.open(Passage(), true));
        QCOMPARE(reading.passage(), psalm23());
    }

    void stepStopsAtTheEnds()
    {
        BibleReading reading;
        reading.open(psalm23(), true);
        const QList<BibleScreen> screens = screensOf(psalm23(), true);
        QVERIFY(!reading.step(-1, screens));
        QCOMPARE(reading.screenIndex(screens), 0);
        for (int i = 1; i < screens.size(); ++i)
            QVERIFY(reading.step(1, screens));
        QCOMPARE(reading.screenIndex(screens), screens.size() - 1);
        QCOMPARE(reading.verse(), 6);
        QVERIFY(!reading.step(1, screens));
        QCOMPARE(reading.verse(), 6);
        QVERIFY(!reading.step(1, {}));
        QCOMPARE(reading.screenIndex({}), -1);
    }

    void stepWalksThroughTheParts()
    {
        BibleReading reading;
        reading.open(psalm23(), true);
        const QList<BibleScreen> screens = screensOf(psalm23(), true);
        reading.step(1, screens);
        reading.step(1, screens);
        reading.step(1, screens);
        QCOMPARE(reading.verse(), 4);
        QCOMPARE(reading.part(), 0);
        reading.step(1, screens);
        QCOMPARE(reading.verse(), 4);
        QCOMPARE(reading.part(), 1);
        reading.step(-1, screens);
        QCOMPARE(reading.part(), 0);
    }

    void hiddenFirstNextOnlyShows()
    {
        BibleReading reading;
        reading.open(psalm23(), false);
        const QList<BibleScreen> screens = screensOf(psalm23(), true);
        QVERIFY(reading.step(1, screens));
        QVERIFY(reading.visible());
        QCOMPARE(reading.verse(), 1);
        QVERIFY(reading.step(1, screens));
        QCOMPARE(reading.verse(), 2);
        reading.setVisible(false);
        QVERIFY(reading.step(-1, screens)); // para trás anda sem mostrar
        QCOMPARE(reading.verse(), 1);
        QVERIFY(!reading.visible());
    }

    void twoStylesStayOnTheSameVerse()
    {
        BibleReading reading;
        reading.open(psalm23(), true);
        const QList<BibleScreen> single = screensOf(psalm23(), true);  // 1,2,3,4a,4b,5,6
        const QList<BibleScreen> joined = screensOf(psalm23(), false); // 1–3,4a,4b,5–6
        reading.step(1, single); // versículo 2
        QCOMPARE(reading.screenIndex(single), 1);
        QCOMPARE(reading.screenIndex(joined), 0);
        reading.step(1, joined); // a tela seguinte do outro estilo: 4, parte 1
        QCOMPARE(reading.verse(), 4);
        QCOMPARE(reading.screenIndex(single), 3);
        reading.step(1, single); // 4, parte 2
        QCOMPARE(reading.screenIndex(joined), 2);
        reading.step(1, single); // 5
        QCOMPARE(reading.screenIndex(joined), 3);
        reading.step(1, single); // 6
        QCOMPARE(reading.screenIndex(joined), 3);
    }

    void jumpToVerseInsideThePassage()
    {
        BibleReading reading;
        QVERIFY(!reading.jumpToVerse(1));
        reading.open(john3(), true);
        QVERIFY(reading.jumpToVerse(18));
        QCOMPARE(reading.verse(), 18);
        QVERIFY(!reading.jumpToVerse(19));
        QVERIFY(!reading.jumpToVerse(15));
        const QList<BibleScreen> screens = screensOf(john3(), true); // 16, 18 (o 17 é vazio)
        QCOMPARE(reading.screenIndex(screens), 1);
        reading.jumpToVerse(17);
        QCOMPARE(reading.screenIndex(screens), 0);
        QVERIFY(reading.first(screens));
        QCOMPARE(reading.verse(), 16);
    }

    void queueRules()
    {
        BibleReading reading;
        reading.open(psalm23(), true);
        QCOMPARE(reading.enqueue(john3()), 1);
        QCOMPARE(reading.enqueue(john3()), 1); // sem duplicar
        QCOMPARE(reading.enqueue(Passage()), -1);
        QVERIFY(!reading.removeFromQueue(0)); // a atual
        QVERIFY(reading.moveInQueue(1, 0));
        QCOMPARE(reading.queue().items(), (QList<Passage>{john3(), psalm23()}));
        QVERIFY(!reading.removeFromQueue(1)); // a atual, agora na posição 1
        QVERIFY(!reading.moveInQueue(0, 5));
        QVERIFY(reading.removeFromQueue(0));
        QCOMPARE(reading.queue().size(), 1);
    }

    void openQueuedGoesToTheNeighbour()
    {
        BibleReading reading;
        reading.enqueue(psalm23());
        reading.enqueue(john3());
        QVERIFY(reading.openQueued(1)); // sem passagem: a primeira
        QCOMPARE(reading.passage(), psalm23());
        reading.jumpToVerse(3);
        reading.setVisible(true);
        QVERIFY(reading.openQueued(1));
        QCOMPARE(reading.passage(), john3());
        QCOMPARE(reading.verse(), 16);
        QVERIFY(reading.visible());
        QVERIFY(!reading.openQueued(1));
        QVERIFY(reading.openQueued(-1));
        QCOMPARE(reading.passage(), psalm23());
        QVERIFY(!reading.openQueued(-1));
    }

    void mapRoundTrip()
    {
        BibleReading reading;
        reading.open(psalm23(), true);
        reading.enqueue(john3());
        reading.step(1, screensOf(psalm23(), true));
        reading.step(1, screensOf(psalm23(), true));
        reading.step(1, screensOf(psalm23(), true));
        reading.step(1, screensOf(psalm23(), true)); // 4, parte 1
        const QVariantMap map = reading.toMap();
        QCOMPARE(map.value(QStringLiteral("verse")).toInt(), 4);
        QCOMPARE(map.value(QStringLiteral("part")).toInt(), 1);
        QCOMPARE(map.value(QStringLiteral("queue")).toList().size(), 2);
        QCOMPARE(BibleReading::fromMap(map), reading);
        QCOMPARE(BibleReading::fromMap({}), BibleReading());
    }

    void fromMapRepairsBadValues()
    {
        QVariantMap map = BibleReading().toMap();
        map.insert(QStringLiteral("passage"), john3().toMap());
        map.insert(QStringLiteral("verse"), 99);
        map.insert(QStringLiteral("part"), -3);
        const BibleReading reading = BibleReading::fromMap(map);
        QCOMPARE(reading.verse(), 16); // fora da passagem: o começo
        QCOMPARE(reading.part(), 0);
        QCOMPARE(reading.queue().items(), QList<Passage>{john3()}); // a atual sempre está na fila
    }
};

QTEST_GUILESS_MAIN(ReadingTest)
#include "tst_bb_reading.moc"
