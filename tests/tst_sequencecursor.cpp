#include "MediaItem.h"
#include "SequenceCursor.h"

#include <QTest>

#include <algorithm>
#include <numeric>

using namespace fourclip;

class TestSequenceCursor : public QObject
{
    Q_OBJECT

private slots:
    void walksForwardAndBack()
    {
        SequenceCursor cursor;
        cursor.reset(3, false);
        QCOMPARE(cursor.position(), 0);
        QVERIFY(cursor.step(+1));
        QVERIFY(cursor.step(+1));
        QCOMPARE(cursor.currentItem(), 2);
        QVERIFY(cursor.step(-1));
        QCOMPARE(cursor.position(), 1);
    }

    void stopsAtTheEndsWithoutLoop()
    {
        SequenceCursor cursor;
        cursor.reset(2, false);
        QVERIFY(!cursor.step(-1));
        QCOMPARE(cursor.position(), 0);
        cursor.step(+1);
        QVERIFY(!cursor.step(+1)); // fim da lista: para no último
        QCOMPARE(cursor.position(), 1);
    }

    void wrapsAroundWithLoop()
    {
        SequenceCursor cursor;
        cursor.reset(3, true);
        QVERIFY(cursor.step(-1));
        QCOMPARE(cursor.position(), 2);
        QVERIFY(cursor.step(+1));
        QCOMPARE(cursor.position(), 0);
    }

    void shuffleKeepsEveryItemOnce()
    {
        SequenceCursor cursor;
        cursor.reset(10, false, true, 42);
        QList<int> seen;
        do {
            seen.append(cursor.currentItem());
        } while (cursor.step(+1));
        std::sort(seen.begin(), seen.end());
        QList<int> expected(10);
        std::iota(expected.begin(), expected.end(), 0);
        QCOMPARE(seen, expected);
    }

    void emptySequenceIsSafe()
    {
        SequenceCursor cursor;
        cursor.reset(0, true);
        QCOMPARE(cursor.currentItem(), -1);
        QVERIFY(!cursor.step(+1));
        QCOMPARE(cursor.itemAt(+1), -1);
    }

    // A próxima e a anterior (para ler a imagem antes) seguem as mesmas pontas do step, sem andar.
    void itemAtPeeksWithoutMoving()
    {
        SequenceCursor cursor;
        cursor.reset(3, false);
        QCOMPARE(cursor.itemAt(+1), 1);
        QCOMPARE(cursor.itemAt(-1), -1); // antes do começo, sem repetir
        QCOMPARE(cursor.position(), 0);
        cursor.step(+2);
        QCOMPARE(cursor.itemAt(+1), -1);

        cursor.reset(3, true);
        QCOMPARE(cursor.itemAt(-1), 2); // com repetir, a anterior do primeiro é o último
    }

    void itemAtFollowsTheShuffledOrder()
    {
        SequenceCursor cursor;
        cursor.reset(10, false, true, 42);
        const int next = cursor.itemAt(+1);
        QVERIFY(cursor.step(+1));
        QCOMPARE(cursor.currentItem(), next);
    }

    void mediaTypeComesFromExtension()
    {
        MediaItem::Type type;
        QVERIFY(MediaItem::typeOf(QStringLiteral("/x/aviso.PNG"), &type));
        QCOMPARE(type, MediaItem::Type::Image);
        QVERIFY(MediaItem::typeOf(QStringLiteral("vinheta.mov"), &type));
        QCOMPARE(type, MediaItem::Type::Video);
        QVERIFY(MediaItem::typeOf(QStringLiteral("preludio.mp3"), &type));
        QCOMPARE(type, MediaItem::Type::Audio);
        QVERIFY(!MediaItem::typeOf(QStringLiteral("culto.pdf"), &type));
    }

    void mediaItemsRoundTripThroughSettings()
    {
        const QVariantList stored{QVariantMap{{QStringLiteral("file"), QStringLiteral("a.png")},
                                              {QStringLiteral("seconds"), 5.0}},
                                  QVariantMap{{QStringLiteral("file"), QStringLiteral("b.docx")}}, // ignorado
                                  QVariantMap{{QStringLiteral("file"), QStringLiteral("c.mp4")}}};
        const QList<MediaItem> items = MediaItem::fromSettings(stored);
        QCOMPARE(items.size(), 2);
        QCOMPARE(items.at(0).imageSeconds, 5.0);
        QCOMPARE(items.at(1).imageSeconds, MediaItem::DefaultImageSeconds);
        QCOMPARE(MediaItem::fromSettings(MediaItem::toSettings(items)).size(), 2);
    }
};

QTEST_GUILESS_MAIN(TestSequenceCursor)
#include "tst_sequencecursor.moc"
