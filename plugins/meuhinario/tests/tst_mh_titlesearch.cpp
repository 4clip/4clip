#include "Actions.h"
#include "HymnTitleSearch.h"
#include "LibraryStore.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip::meuhinario;

namespace {

const QString Harpa = QStringLiteral("Harpa Cristã");
const QString Cantor = QStringLiteral("Cantor Cristão");

Hymn hymn(int id, int number, const QString &name, int hymnalId)
{
    Hymn value;
    value.id = id;
    value.number = number;
    value.name = name;
    value.hymnalId = hymnalId;
    value.hymnalName = hymnalId == 1 ? Harpa : Cantor;
    value.lyric = QStringLiteral("letra");
    return value;
}

} // namespace

// A busca da função HymnSearch da API: no cache deste computador, sem acento nem maiúsculas,
// por título e número, com quem começa com o texto primeiro.
class TestTitleSearch : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        QVERIFY(m_dir.isValid());
        m_store = std::make_unique<LibraryStore>(m_dir.path() + QStringLiteral("/library"));
        m_store->saveHymnals({{1, Harpa, Harpa, 4, false}, {2, Cantor, Cantor, 1, false}});
        m_store->upsertHymn(hymn(1, 1, QStringLiteral("Chuvas de Graça"), 1));
        m_store->upsertHymn(hymn(2, 12, QStringLiteral("Graça Excelsa"), 1));
        m_store->upsertHymn(hymn(3, 15, QStringLiteral("Conversão"), 1));
        m_store->upsertHymn(hymn(4, 120, QStringLiteral("Maravilhosa graça"), 1));
        m_store->upsertHymn(hymn(5, 12, QStringLiteral("Ó GRAÇA real"), 2));
        m_search = std::make_unique<HymnTitleSearch>(m_store.get());
    }
    void cleanup()
    {
        m_search.reset();
        m_store.reset();
    }

    void titleStartingWithTheTextComesFirstIgnoringCaseAndAccents()
    {
        QCOMPARE(titles({QStringLiteral("GRACA")}),
                 (QStringList{QStringLiteral("Graça Excelsa"), QStringLiteral("Chuvas de Graça"),
                              QStringLiteral("Maravilhosa graça"), QStringLiteral("Ó GRAÇA real")}));
        QCOMPARE(titles({QStringLiteral("conversao")}), QStringList{QStringLiteral("Conversão")});
        QVERIFY(titles({QStringLiteral("aleluia")}).isEmpty());
    }

    // Número: o igual primeiro (dos dois hinários), depois títulos, depois quem começa com ele.
    void numberFindsTheSameNumberThenThePrefix()
    {
        QCOMPARE(titles({QStringLiteral("12")}),
                 (QStringList{QStringLiteral("Graça Excelsa"), QStringLiteral("Ó GRAÇA real"),
                              QStringLiteral("Maravilhosa graça")}));
        QCOMPARE(titles({QStringLiteral("015")}), QStringList{QStringLiteral("Conversão")});
    }

    void resultCarriesHymnalNumberAndTitle()
    {
        const QVariantList results = m_search->find({QStringLiteral("convers"), {}, 20});
        QCOMPARE(results.size(), 1);
        const QVariantMap first = results.constFirst().toMap();
        QCOMPARE(first.value(QStringLiteral("hymnal")).toString(), Harpa);
        QCOMPARE(first.value(QStringLiteral("number")).toInt(), 15);
        QCOMPARE(first.value(QStringLiteral("title")).toString(), QStringLiteral("Conversão"));
        QCOMPARE(first.size(), 3);
    }

    void hymnalAndLimitNarrowTheResult()
    {
        QCOMPARE(titles({QStringLiteral("graça"), QStringLiteral("cantor cristão")}), QStringList{QStringLiteral("Ó GRAÇA real")});
        QCOMPARE(titles({QStringLiteral("graça"), QStringLiteral("1")}).size(), 3);
        QCOMPARE(titles({QStringLiteral("graça"), {}, 2}),
                 (QStringList{QStringLiteral("Graça Excelsa"), QStringLiteral("Chuvas de Graça")}));
        QVERIFY(titles({QStringLiteral("  ")}).isEmpty());
    }

    void requestFromParamsAppliesDefaultAndMaximum()
    {
        const auto request = [](const QString &limit) {
            return HymnTitleSearch::requestFrom({{Actions::QueryParam, QStringLiteral(" graça ")},
                                                 {Actions::LimitParam, limit}});
        };
        QCOMPARE(request(QStringLiteral("5")).limit, 5);
        QCOMPARE(request(QStringLiteral("500")).limit, HymnTitleSearch::MaxLimit);
        QCOMPARE(request(QStringLiteral("zero")).limit, HymnTitleSearch::DefaultLimit);
        QCOMPARE(request(QString()).limit, HymnTitleSearch::DefaultLimit);
        QCOMPARE(request(QString()).query, QStringLiteral("graça"));
    }

    // O app busca a cada tecla: sem gravação no store, a busca não relê o disco.
    void unchangedStoreIsNotReadAgain()
    {
        QCOMPARE(titles({QStringLiteral("convers")}), QStringList{QStringLiteral("Conversão")});
        QVERIFY(QFile::remove(m_dir.path() + QStringLiteral("/library/hymns.json")));
        QCOMPARE(titles({QStringLiteral("convers")}), QStringList{QStringLiteral("Conversão")});
    }

    void storeWriteRefreshesTheIndex()
    {
        QVERIFY(titles({QStringLiteral("aleluia")}).isEmpty());
        QVERIFY(m_store->upsertHymn(hymn(6, 30, QStringLiteral("Aleluia"), 2)));
        QCOMPARE(titles({QStringLiteral("aleluia")}), QStringList{QStringLiteral("Aleluia")});
        QVERIFY(m_store->removeHymn(6));
        QVERIFY(titles({QStringLiteral("aleluia")}).isEmpty());
    }

private:
    QStringList titles(const HymnTitleSearch::Request &request)
    {
        QStringList names;
        for (const QVariant &result : m_search->find(request))
            names.append(result.toMap().value(QStringLiteral("title")).toString());
        return names;
    }

    QTemporaryDir m_dir;
    std::unique_ptr<LibraryStore> m_store;
    std::unique_ptr<HymnTitleSearch> m_search;
};

QTEST_MAIN(TestTitleSearch)
#include "tst_mh_titlesearch.moc"
