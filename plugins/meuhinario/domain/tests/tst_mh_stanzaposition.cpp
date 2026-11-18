#include "StanzaPosition.h"

#include <QTest>

using namespace take::meuhinario;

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
    }

    void endSlideAndEmptyHymnAreNotStanzas()
    {
        const StanzaPosition end = StanzaPosition::of(hymn(), 3);
        QVERIFY(end.end);
        QCOMPARE(end.stanza, 0);
        QVERIFY(end.firstLine.isEmpty());

        const StanzaPosition empty = StanzaPosition::of(Hymn {}, 0);
        QVERIFY(empty.end);
        QCOMPARE(empty.stanzas, 0);
    }
};

QTEST_GUILESS_MAIN(TestStanzaPosition)
#include "tst_mh_stanzaposition.moc"
