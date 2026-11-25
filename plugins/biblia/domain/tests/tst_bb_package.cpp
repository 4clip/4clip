#include "BibleSamples.h"
#include "PackageReader.h"

#include <QJsonArray>
#include <QTest>

#include <functional>

using namespace fourclip::biblia;

namespace {

using Mutation = std::function<void(QJsonObject &)>;

QJsonObject bookAt(const QJsonObject &root, int index)
{
    return root.value(QLatin1String("books")).toArray().at(index).toObject();
}

void setBookAt(QJsonObject &root, int index, const QJsonObject &book)
{
    QJsonArray books = root.value(QLatin1String("books")).toArray();
    books.replace(index, book);
    root.insert(QLatin1String("books"), books);
}

// Troca os versículos do primeiro capítulo do primeiro livro (Salmos 23).
void setPsalmVerses(QJsonObject &root, const QJsonArray &verses)
{
    QJsonObject book = bookAt(root, 0);
    book.insert(QLatin1String("chapters"), QJsonObject{{QStringLiteral("23"), verses}});
    setBookAt(root, 0, book);
}

QJsonObject verse(int number, int end, const QString &text)
{
    return {{QStringLiteral("number"), number}, {QStringLiteral("end"), end}, {QStringLiteral("text"), text}};
}

void setVersion(QJsonObject &root, const QString &key, const QJsonValue &value)
{
    QJsonObject version = root.value(QLatin1String("version")).toObject();
    version.insert(key, value);
    root.insert(QLatin1String("version"), version);
}

} // namespace

class PackageTest : public QObject
{
    Q_OBJECT

private slots:
    void readsTheMiniPackage()
    {
        QString problem;
        const std::optional<BiblePackage> package = PackageReader::read(samples::miniBytes(), &problem);
        QVERIFY2(package, qPrintable(problem));
        QCOMPARE(package->version().id, QStringLiteral("mini"));
        QCOMPARE(package->version().abbreviation, QStringLiteral("BT"));
        QCOMPARE(package->version().name, QStringLiteral("Bíblia de Teste"));
        QVERIFY(package->version().partial);
        QCOMPARE(package->books().size(), 4);
        QCOMPARE(package->books().at(1).code, QStringLiteral("JHN"));
        QCOMPARE(package->book(QStringLiteral("PSA"))->chapters, QList<int>{23});
        QCOMPARE(package->chapter(QStringLiteral("JHN"), 3).size(), 36);
        QVERIFY(package->chapter(QStringLiteral("JHN"), 3).at(16).isBlank());
        QCOMPARE(package->chapter(QStringLiteral("4MA"), 8).at(1).label(), QStringLiteral("28–29"));
        QVERIFY(package->chapter(QStringLiteral("PSA"), 99).isEmpty());
        QVERIFY(!package->book(QStringLiteral("GEN")));
        QCOMPARE(package->verseCount(), 6 + 35 + 3 + 3); // o 17 de João não conta
    }

    void completeCoverageIsNotPartial()
    {
        QJsonObject root = samples::miniJson();
        setVersion(root, QStringLiteral("coverage"), QStringLiteral("source-complete"));
        const auto package = PackageReader::read(samples::toBytes(root));
        QVERIFY(package);
        QVERIFY(!package->version().partial);
    }

    void chaptersAreSortedByNumber()
    {
        QJsonObject root = samples::miniJson();
        QJsonObject book = bookAt(root, 0);
        const QJsonArray verses{verse(1, 1, QStringLiteral("[a]"))};
        book.insert(QLatin1String("chapters"),
            QJsonObject{{QStringLiteral("10"), verses}, {QStringLiteral("2"), verses}, {QStringLiteral("23"), verses}});
        setBookAt(root, 0, book);
        const auto package = PackageReader::read(samples::toBytes(root));
        QVERIFY(package);
        QCOMPARE(package->book(QStringLiteral("PSA"))->chapters, (QList<int>{2, 10, 23}));
    }

    void rejectsWhatTheServerRejects()
    {
        QList<std::pair<QString, Mutation>> cases;
        const auto add = [&cases](const char *name, const Mutation &mutate) {
            cases.append({QString::fromUtf8(name), mutate});
        };

        add("schema 2", [](QJsonObject &root) { root.insert(QLatin1String("schema_version"), 2); });
        add("chave desconhecida no topo", [](QJsonObject &root) { root.insert(QLatin1String("extra"), 1); });
        add("sem livros", [](QJsonObject &root) { root.insert(QLatin1String("books"), QJsonArray()); });
        add("id de versão inválido", [](QJsonObject &root) {
            setVersion(root, QStringLiteral("id"), QStringLiteral("Mini Teste"));
        });
        add("versão sem sigla", [](QJsonObject &root) {
            setVersion(root, QStringLiteral("abbreviation"), QStringLiteral(" "));
        });
        add("chave desconhecida no livro", [](QJsonObject &root) {
            QJsonObject book = bookAt(root, 0);
            book.insert(QLatin1String("extra"), 1);
            setBookAt(root, 0, book);
        });
        add("livro repetido", [](QJsonObject &root) {
            QJsonObject book = bookAt(root, 1);
            book.insert(QLatin1String("id"), QStringLiteral("PSA"));
            setBookAt(root, 1, book);
        });
        add("id de livro minúsculo", [](QJsonObject &root) {
            QJsonObject book = bookAt(root, 0);
            book.insert(QLatin1String("id"), QStringLiteral("psa"));
            setBookAt(root, 0, book);
        });
        add("capítulo não numérico", [](QJsonObject &root) {
            QJsonObject book = bookAt(root, 0);
            book.insert(QLatin1String("chapters"), QJsonObject{{QStringLiteral("um"), QJsonArray{verse(1, 1, QStringLiteral("a"))}}});
            setBookAt(root, 0, book);
        });
        add("capítulo repetido (1 e 01)", [](QJsonObject &root) {
            QJsonObject book = bookAt(root, 0);
            const QJsonArray verses{verse(1, 1, QStringLiteral("a"))};
            book.insert(QLatin1String("chapters"), QJsonObject{{QStringLiteral("1"), verses}, {QStringLiteral("01"), verses}});
            setBookAt(root, 0, book);
        });
        add("capítulo 201", [](QJsonObject &root) {
            QJsonObject book = bookAt(root, 0);
            book.insert(QLatin1String("chapters"), QJsonObject{{QStringLiteral("201"), QJsonArray{verse(1, 1, QStringLiteral("a"))}}});
            setBookAt(root, 0, book);
        });
        add("capítulo vazio", [](QJsonObject &root) { setPsalmVerses(root, QJsonArray()); });
        add("versículos sobrepostos", [](QJsonObject &root) {
            setPsalmVerses(root, {verse(1, 2, QStringLiteral("a")), verse(2, 2, QStringLiteral("b"))});
        });
        add("versículo fora de ordem", [](QJsonObject &root) {
            setPsalmVerses(root, {verse(3, 3, QStringLiteral("a")), verse(2, 2, QStringLiteral("b"))});
        });
        add("end menor que number", [](QJsonObject &root) {
            setPsalmVerses(root, {verse(3, 2, QStringLiteral("a"))});
        });
        add("versículo 301", [](QJsonObject &root) {
            setPsalmVerses(root, {verse(301, 301, QStringLiteral("a"))});
        });
        add("chave desconhecida no versículo", [](QJsonObject &root) {
            QJsonObject item = verse(1, 1, QStringLiteral("a"));
            item.insert(QLatin1String("note"), QStringLiteral("x"));
            setPsalmVerses(root, {item});
        });
        add("versículo sem texto", [](QJsonObject &root) {
            setPsalmVerses(root, {QJsonObject{{QStringLiteral("number"), 1}, {QStringLiteral("end"), 1}}});
        });
        add("caractere de controle", [](QJsonObject &root) {
            setPsalmVerses(root, {verse(1, 1, QStringLiteral("a") + QChar(0x07) + QStringLiteral("b"))});
        });
        add("número não inteiro", [](QJsonObject &root) {
            setPsalmVerses(root, {QJsonObject{{QStringLiteral("number"), 1.5}, {QStringLiteral("end"), 2}, {QStringLiteral("text"), QStringLiteral("a")}}});
        });

        for (const auto &[name, mutate] : cases) {
            QJsonObject root = samples::miniJson();
            QVERIFY(PackageReader::read(samples::toBytes(root)));
            mutate(root);
            QString problem;
            QVERIFY2(!PackageReader::read(samples::toBytes(root), &problem), qPrintable(name));
            QVERIFY2(!problem.isEmpty(), qPrintable(name));
        }
    }

    void acceptsTabsAndLineBreaksAndBlankText()
    {
        QJsonObject root = samples::miniJson();
        setPsalmVerses(root, {verse(1, 1, QStringLiteral("a\tb\nc\r\nd")), verse(2, 2, QString())});
        QVERIFY(PackageReader::read(samples::toBytes(root)));
    }

    void rejectsInvalidJson()
    {
        QVERIFY(!PackageReader::read(QByteArrayLiteral("{\"schema_version\": 1,")));
        QVERIFY(!PackageReader::read(QByteArrayLiteral("[]")));
    }
};

QTEST_GUILESS_MAIN(PackageTest)
#include "tst_bb_package.moc"
