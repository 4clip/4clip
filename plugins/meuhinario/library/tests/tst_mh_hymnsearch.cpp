#include "HymnSearch.h"

#include <QTest>

using namespace fourclip::meuhinario;

namespace {

Hymn hymn(int id, int hymnalId, int number, const QString &name, const QString &lyric = {})
{
    Hymn h;
    h.id = id;
    h.hymnalId = hymnalId;
    h.number = number;
    h.name = name;
    h.lyric = lyric;
    return h;
}

QList<int> ids(const QList<Hymn> &hymns)
{
    QList<int> list;
    for (const Hymn &h : hymns)
        list.append(h.id);
    return list;
}

QList<Hymn> library()
{
    Hymn favorite = hymn(4, 2, 1, QStringLiteral("Castelo Forte"), QStringLiteral("Castelo forte é nosso Deus"));
    favorite.favorite = true;
    Hymn positioned = hymn(5, 2, 300, QStringLiteral("Saudação"), QStringLiteral("Paz seja convosco"));
    positioned.position = 2; // vem logo depois do 1 no repertório
    return {
        hymn(1, 1, 15, QStringLiteral("Ó, Graça Excelsa!"), QStringLiteral("Graça excelsa\n*Que me salvou")),
        hymn(2, 1, 1, QStringLiteral("Chuvas de Bênçãos"), QStringLiteral("Chuvas de bênçãos teremos")),
        hymn(3, 1, 150, QStringLiteral("Mais perto"), QStringLiteral("Mais perto quero estar, meu Deus")),
        favorite,
        positioned,
        hymn(6, 2, 10, QStringLiteral("Santo, santo, santo"), QStringLiteral("Deus Todo-Poderoso")),
    };
}

} // namespace

class TestHymnSearch : public QObject
{
    Q_OBJECT

private slots:
    void normalizeRemovesAccentsCaseAndPunctuation()
    {
        QCOMPARE(HymnSearch::normalize(QStringLiteral("Ó, Graça  Excelsa!")), QStringLiteral("o graca excelsa"));
        QCOMPARE(HymnSearch::normalize(QStringLiteral("Bênçãos\n*Refrão")), QStringLiteral("bencaos refrao"));
        QCOMPARE(HymnSearch::normalize(QStringLiteral("Ünïcödé çÇ")), QStringLiteral("unicode cc"));
    }

    void emptyTextListsAllInRepertoireOrder()
    {
        const HymnSearch search(library());
        QCOMPARE(search.size(), 6);
        QCOMPARE(ids(search.find({})), (QList<int>{2, 1, 3, 4, 5, 6}));
    }

    void numberMatchesByPrefix()
    {
        const HymnSearch search(library());
        QCOMPARE(ids(search.find({QStringLiteral("15")})), (QList<int>{1, 3}));
        QCOMPARE(ids(search.find({QStringLiteral("1")})), (QList<int>{2, 1, 3, 4, 6}));
        QCOMPARE(ids(search.find({QStringLiteral(" 300 ")})), QList<int>{5});
    }

    void textIgnoresAccentsAndCase()
    {
        const HymnSearch search(library());
        QCOMPARE(ids(search.find({QStringLiteral("graca")})), QList<int>{1});
        QCOMPARE(ids(search.find({QStringLiteral("BENÇÃO")})), QList<int>{2});
        QCOMPARE(ids(search.find({QStringLiteral("saudacao")})), QList<int>{5});
    }

    void textSearchesLyric()
    {
        const HymnSearch search(library());
        QCOMPARE(ids(search.find({QStringLiteral("deus")})), (QList<int>{3, 4, 6}));
        QCOMPARE(ids(search.find({QStringLiteral("excelsa que me")})), QList<int>{1}); // atravessa linhas e o '*'
        QVERIFY(search.find({QStringLiteral("inexistente")}).isEmpty());
    }

    void filtersByHymnalAndFavorites()
    {
        const HymnSearch search(library());
        QCOMPARE(ids(search.find({QStringLiteral("deus"), 2})), (QList<int>{4, 6}));
        QCOMPARE(ids(search.find({QString(), 0, true})), QList<int>{4});
        QCOMPARE(ids(search.find({QString(), 1})), (QList<int>{2, 1, 3}));
    }
};

QTEST_GUILESS_MAIN(TestHymnSearch)
#include "tst_mh_hymnsearch.moc"
