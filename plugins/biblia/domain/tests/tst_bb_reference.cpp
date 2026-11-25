#include "BibleSamples.h"
#include "ReferenceParser.h"

#include <QTest>

using namespace fourclip::biblia;

namespace {

std::optional<ParsedReference> parse(const QString &text)
{
    static const QList<Book> Books = samples::miniPackage().books();
    return ReferenceParser::parse(text, Books);
}

std::optional<ParsedReference> reference(const QString &book, int chapter, int start, int end)
{
    return ParsedReference{book, chapter, start, end};
}

} // namespace

class ReferenceTest : public QObject
{
    Q_OBJECT

private slots:
    void abbreviationsWithDotOrColon()
    {
        QCOMPARE(parse(QStringLiteral("Sl 23.1-3")), reference(QStringLiteral("PSA"), 23, 1, 3));
        QCOMPARE(parse(QStringLiteral("Sl 23:1")), reference(QStringLiteral("PSA"), 23, 1, 1));
        QCOMPARE(parse(QStringLiteral("  Sl. 23 . 2 – 4 ")), reference(QStringLiteral("PSA"), 23, 2, 4));
        QCOMPARE(parse(QStringLiteral("Jo 3:16")), reference(QStringLiteral("JHN"), 3, 16, 16));
        QCOMPARE(parse(QStringLiteral("Jo 3:16—18")), reference(QStringLiteral("JHN"), 3, 16, 18));
    }

    void joaoAndJo()
    {
        QCOMPARE(parse(QStringLiteral("jo 3:16"))->book, QStringLiteral("JHN"));
        QCOMPARE(parse(QStringLiteral("JO 3:16"))->book, QStringLiteral("JHN"));
        QCOMPARE(parse(QStringLiteral("Jó 1:1"))->book, QStringLiteral("JOB"));
        QCOMPARE(parse(QStringLiteral("jó 1:1"))->book, QStringLiteral("JOB"));
        QCOMPARE(parse(QStringLiteral("João 3:16"))->book, QStringLiteral("JHN"));
        QCOMPARE(parse(QStringLiteral("joao 3:16"))->book, QStringLiteral("JHN"));
        QCOMPARE(parse(QStringLiteral("JOB 1"))->book, QStringLiteral("JOB"));
    }

    void numberedBooks()
    {
        const QList<Book> books{{QStringLiteral("1CO"), QStringLiteral("1 Coríntios"), {13}},
            {QStringLiteral("2CO"), QStringLiteral("2 Coríntios"), {1}}};
        const std::optional<ParsedReference> expected = reference(QStringLiteral("1CO"), 13, 4, 7);
        QCOMPARE(ReferenceParser::parse(QStringLiteral("1 Co 13:4–7"), books), expected);
        QCOMPARE(ReferenceParser::parse(QStringLiteral("1Co 13:4-7"), books), expected);
        QCOMPARE(ReferenceParser::parse(QStringLiteral("1 co 13.4-7"), books), expected);
        QCOMPARE(ReferenceParser::parse(QStringLiteral("1 Coríntios 13:4-7"), books), expected);
        QCOMPARE(ReferenceParser::parse(QStringLiteral("1 cor 13:4-7"), books), expected);
        QCOMPARE(ReferenceParser::parse(QStringLiteral("2Co 1"), books)->book, QStringLiteral("2CO"));
        QCOMPARE(parse(QStringLiteral("4 Macabeus 8:28")), reference(QStringLiteral("4MA"), 8, 28, 28));
    }

    void wholeChapter()
    {
        const auto psalm = parse(QStringLiteral("Salmos 23"));
        QCOMPARE(psalm, reference(QStringLiteral("PSA"), 23, 0, 0));
        QVERIFY(psalm->isWholeChapter());
        QCOMPARE(parse(QStringLiteral("salmo 23")), reference(QStringLiteral("PSA"), 23, 0, 0)); // prefixo
        QCOMPARE(parse(QStringLiteral("SALMOS 23")), reference(QStringLiteral("PSA"), 23, 0, 0));
    }

    void rejects()
    {
        QVERIFY(!parse(QStringLiteral("Gn 1:1")));       // livro fora do pacote
        QVERIFY(!parse(QStringLiteral("Sl 24:1")));      // capítulo inexistente
        QVERIFY(!parse(QStringLiteral("Jo 3:16-4:2")));  // faixa entre capítulos
        QVERIFY(!parse(QStringLiteral("Sl 23:3-1")));    // início depois do fim
        QVERIFY(!parse(QStringLiteral("Sl 23:0")));
        QVERIFY(!parse(QStringLiteral("Sa 23")));        // prefixo curto demais
        QVERIFY(!parse(QStringLiteral("23:1")));
        QVERIFY(!parse(QStringLiteral("Salmos")));
        QVERIFY(!parse(QString()));
        QVERIFY(!parse(QStringLiteral("Sl 23:1 a 3")));
    }
};

QTEST_GUILESS_MAIN(ReferenceTest)
#include "tst_bb_reference.moc"
