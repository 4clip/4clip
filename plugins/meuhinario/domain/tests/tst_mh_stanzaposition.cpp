#include "StanzaPosition.h"

#include <QTest>

using namespace fourclip::meuhinario;

namespace {

// Estrofe, refrão, estrofe: `verse` 0, 1 e 2; a tela final é o 3.
Hymn hymn()
{
    Hymn value;
    value.id = 15;
    value.lyric = QStringLiteral("a1\na2\na3\na4\n\n*c1\n*c2\n\nb1\nb2\nb3\nb4");
    return value;
}

} // namespace

// Posição da estrofe para o evento hymn.changed: 1ª, 2ª… sem contar o refrão.
class TestStanzaPosition : public QObject
{
    Q_OBJECT

private slots:
    void countsStanzasWithoutTheChorus()
    {
        const StanzaPosition first = StanzaPosition::of(hymn(), 0);
        QCOMPARE(first.stanza, 1);
        QCOMPARE(first.stanzas, 2);
        QVERIFY(!first.chorus);
        QVERIFY(!first.end);
        QCOMPARE(first.firstLine, QStringLiteral("a1"));
        QCOMPARE(first.lines, QStringLiteral("a1\na2\na3\na4"));

        const StanzaPosition second = StanzaPosition::of(hymn(), 2);
        QCOMPARE(second.stanza, 2);
        QCOMPARE(second.firstLine, QStringLiteral("b1"));
    }

    void chorusKeepsThePreviousStanzaNumber()
    {
        const StanzaPosition chorus = StanzaPosition::of(hymn(), 1);
        QVERIFY(chorus.chorus);
        QCOMPARE(chorus.stanza, 1);
        QCOMPARE(chorus.stanzas, 2);
        QCOMPARE(chorus.firstLine, QStringLiteral("c1")); // sem o '*'
        QCOMPARE(chorus.lines, QStringLiteral("c1\nc2"));
    }

    void endSlideAndEmptyHymnAreNotStanzas()
    {
        const StanzaPosition end = StanzaPosition::of(hymn(), 3);
        QVERIFY(end.end);
        QCOMPARE(end.stanza, 0);
        QVERIFY(end.firstLine.isEmpty());
        QVERIFY(end.lines.isEmpty());

        const StanzaPosition empty = StanzaPosition::of(Hymn {}, 0);
        QVERIFY(empty.end);
        QCOMPARE(empty.stanzas, 0);
    }

    // O caminho de volta, para "ir à estrofe N" (API do 4clip): a mesma contagem.
    void findsTheVerseOfAStanzaAndOfTheChorus()
    {
        QCOMPARE(StanzaPosition::verseOfStanza(hymn(), 1), 0);
        QCOMPARE(StanzaPosition::verseOfStanza(hymn(), 2), 2);
        QCOMPARE(StanzaPosition::verseOfStanza(hymn(), 3), -1);
        QCOMPARE(StanzaPosition::verseOfStanza(hymn(), 0), -1);
        QCOMPARE(StanzaPosition::verseOfChorus(hymn()), 1);

        Hymn noChorus = hymn();
        noChorus.lyric = QStringLiteral("a1\na2\n\nb1");
        QCOMPARE(StanzaPosition::verseOfChorus(noChorus), -1);
        QCOMPARE(StanzaPosition::verseOfStanza(noChorus, 2), 1);
    }

    void aLongStanzaSplitInScreensCountsOnce()
    {
        Hymn longStanza;
        longStanza.lyric = QStringLiteral("1\n2\n3\n4\n5\n6\n7\n8\n\nb1");
        QCOMPARE(StanzaPosition::verseOfStanza(longStanza, 2), 1);
        QCOMPARE(StanzaPosition::of(longStanza, 0).lines, QStringLiteral("1\n2\n3\n4\n5\n6\n7\n8")); // as duas telas
    }
};

QTEST_GUILESS_MAIN(TestStanzaPosition)
#include "tst_mh_stanzaposition.moc"
