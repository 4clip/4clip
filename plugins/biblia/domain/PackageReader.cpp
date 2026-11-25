#include "PackageReader.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <utility>

namespace fourclip::biblia::PackageReader {

namespace {

constexpr int SchemaVersion = 1;
constexpr int MaxBooks = 200;
constexpr int MaxChapterNumber = 200;
constexpr int MaxChapters = 200;
constexpr int MaxVersesPerChapter = 300;
constexpr int MaxVerseNumber = 300;
constexpr qsizetype MaxTextLength = 20000;
constexpr qsizetype MaxVersionNameLength = 200;
constexpr qsizetype MaxAbbreviationLength = 30;
constexpr qsizetype MaxBookNameLength = 120;

const QLatin1String SchemaKey("schema_version"), VersionKey("version"), BooksKey("books");
const QLatin1String IdKey("id"), NameKey("name"), ChaptersKey("chapters");
const QLatin1String NumberKey("number"), EndKey("end"), TextKey("text");

std::optional<int> integerOf(const QJsonValue &value)
{
    if (!value.isDouble())
        return std::nullopt;
    const double number = value.toDouble();
    if (number != std::floor(number) || std::abs(number) > std::numeric_limits<int>::max())
        return std::nullopt;
    return int(number);
}

// Mesmo critério do `max:` do Laravel: conta caracteres (pontos de código), não bytes.
qsizetype lengthOf(const QString &text)
{
    return text.toUcs4().size();
}

bool isFilledText(const QJsonValue &value, qsizetype maxLength)
{
    return value.isString() && !value.toString().trimmed().isEmpty() && lengthOf(value.toString()) <= maxLength;
}

bool hasControlCharacters(const QString &text)
{
    return std::any_of(text.cbegin(), text.cend(), [](QChar c) {
        return c.unicode() < 0x20 && c != QLatin1Char('\t') && c != QLatin1Char('\n') && c != QLatin1Char('\r');
    });
}

// O objeto tem exatamente estas chaves (todas presentes, nenhuma a mais).
bool hasExactKeys(const QJsonObject &object, std::initializer_list<QLatin1String> keys)
{
    if (object.size() != qsizetype(keys.size()))
        return false;
    return std::all_of(keys.begin(), keys.end(), [&object](QLatin1String key) { return object.contains(key); });
}

std::optional<int> chapterNumberOf(const QString &key)
{
    static const QRegularExpression Digits(QStringLiteral("^[0-9]{1,3}$"));
    if (!Digits.match(key).hasMatch())
        return std::nullopt;
    const int number = key.toInt();
    if (number < 1 || number > MaxChapterNumber)
        return std::nullopt;
    return number;
}

// Valida e monta o pacote; guarda o primeiro problema encontrado.
class Reader
{
public:
    explicit Reader(QString *problem)
        : m_problem(problem)
    {
    }

    std::optional<BiblePackage> read(const QByteArray &json);

private:
    std::nullopt_t fail(const QString &text);
    bool reject(const QString &text)
    {
        fail(text);
        return false;
    }
    std::optional<VersionInfo> version(const QJsonValue &value);
    bool readBook(const QJsonValue &value, QList<Book> &books, QHash<QString, BiblePackage::Chapters> &chapters);
    std::optional<BiblePackage::Chapters> readChapters(const QJsonValue &value);
    std::optional<QList<Verse>> readVerses(const QJsonValue &value);
    std::optional<Verse> readVerse(const QJsonValue &value, int previousEnd);

    QString *m_problem = nullptr;
};

std::nullopt_t Reader::fail(const QString &text)
{
    if (m_problem && m_problem->isEmpty())
        *m_problem = text;
    return std::nullopt;
}

std::optional<BiblePackage> Reader::read(const QByteArray &json)
{
    const QJsonDocument document = QJsonDocument::fromJson(json);
    const QJsonObject root = document.object();
    if (!document.isObject() || !hasExactKeys(root, {SchemaKey, VersionKey, BooksKey}))
        return fail(QStringLiteral("estrutura do pacote inválida"));
    if (integerOf(root.value(SchemaKey)) != SchemaVersion)
        return fail(QStringLiteral("schema_version diferente de 1"));
    std::optional<VersionInfo> info = version(root.value(VersionKey));
    const QJsonArray bookList = root.value(BooksKey).toArray();
    if (!info || !root.value(BooksKey).isArray() || bookList.isEmpty() || bookList.size() > MaxBooks)
        return fail(QStringLiteral("versão ou lista de livros inválida"));
    QList<Book> books;
    QHash<QString, BiblePackage::Chapters> chapters;
    for (const QJsonValue &book : bookList) {
        if (!readBook(book, books, chapters))
            return std::nullopt;
    }
    return BiblePackage(std::move(*info), std::move(books), std::move(chapters));
}

std::optional<VersionInfo> Reader::version(const QJsonValue &value)
{
    static const QRegularExpression IdPattern(QStringLiteral("^[a-z0-9-]{1,64}$"));
    const QJsonObject object = value.toObject();
    const QString id = object.value(IdKey).toString();
    if (!value.isObject() || !IdPattern.match(id).hasMatch() || !object.value(IdKey).isString())
        return fail(QStringLiteral("id da versão inválido"));
    if (!isFilledText(object.value(NameKey), MaxVersionNameLength)
        || !isFilledText(object.value(QLatin1String("abbreviation")), MaxAbbreviationLength))
        return fail(QStringLiteral("nome ou sigla da versão vazios"));
    VersionInfo info;
    info.id = id;
    info.name = object.value(NameKey).toString();
    info.abbreviation = object.value(QLatin1String("abbreviation")).toString();
    info.language = object.value(QLatin1String("language")).toString();
    info.revision = object.value(QLatin1String("revision")).toString();
    info.partial = object.value(QLatin1String("coverage")).toString() == QLatin1String("partial");
    return info;
}

bool Reader::readBook(const QJsonValue &value, QList<Book> &books, QHash<QString, BiblePackage::Chapters> &chapters)
{
    static const QRegularExpression IdPattern(QStringLiteral("^[A-Z0-9]{3,16}$"));
    const QJsonObject object = value.toObject();
    const QString code = object.value(IdKey).toString();
    if (!value.isObject() || !hasExactKeys(object, {IdKey, NameKey, ChaptersKey}))
        return reject(QStringLiteral("campos desconhecidos no livro"));
    if (!object.value(IdKey).isString() || !IdPattern.match(code).hasMatch() || chapters.contains(code))
        return reject(QStringLiteral("id de livro inválido ou repetido: %1").arg(code));
    if (!isFilledText(object.value(NameKey), MaxBookNameLength))
        return reject(QStringLiteral("livro sem nome: %1").arg(code));
    std::optional<BiblePackage::Chapters> bookChapters = readChapters(object.value(ChaptersKey));
    if (!bookChapters)
        return reject(QStringLiteral("capítulos inválidos em %1").arg(code));
    books.append(Book{code, object.value(NameKey).toString(), bookChapters->keys()});
    chapters.insert(code, std::move(*bookChapters));
    return true;
}

std::optional<BiblePackage::Chapters> Reader::readChapters(const QJsonValue &value)
{
    const QJsonObject object = value.toObject();
    if (!value.isObject() || object.isEmpty() || object.size() > MaxChapters)
        return std::nullopt;
    BiblePackage::Chapters chapters;
    for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
        const std::optional<int> number = chapterNumberOf(it.key());
        std::optional<QList<Verse>> verses = readVerses(it.value());
        if (!number || chapters.contains(*number) || !verses)
            return std::nullopt;
        chapters.insert(*number, std::move(*verses));
    }
    return chapters;
}

std::optional<QList<Verse>> Reader::readVerses(const QJsonValue &value)
{
    const QJsonArray array = value.toArray();
    if (!value.isArray() || array.isEmpty() || array.size() > MaxVersesPerChapter)
        return std::nullopt;
    QList<Verse> verses;
    int previousEnd = 0;
    for (const QJsonValue &item : array) {
        std::optional<Verse> verse = readVerse(item, previousEnd);
        if (!verse)
            return std::nullopt;
        previousEnd = verse->end;
        verses.append(std::move(*verse));
    }
    return verses;
}

std::optional<Verse> Reader::readVerse(const QJsonValue &value, int previousEnd)
{
    const QJsonObject object = value.toObject();
    if (!value.isObject() || !hasExactKeys(object, {NumberKey, EndKey, TextKey}) || !object.value(TextKey).isString())
        return fail(QStringLiteral("versículo com campos inválidos"));
    const std::optional<int> number = integerOf(object.value(NumberKey));
    const std::optional<int> last = integerOf(object.value(EndKey));
    if (!number || !last || *number < 1 || *number <= previousEnd || *last < *number || *last > MaxVerseNumber)
        return fail(QStringLiteral("versículos sobrepostos ou fora de ordem"));
    const QString text = object.value(TextKey).toString();
    if (hasControlCharacters(text) || (text.size() > MaxTextLength && lengthOf(text) > MaxTextLength))
        return fail(QStringLiteral("texto de versículo inválido"));
    return Verse{*number, *last, text};
}

} // namespace

std::optional<BiblePackage> read(const QByteArray &json, QString *problem)
{
    return Reader(problem).read(json);
}

} // namespace fourclip::biblia::PackageReader
