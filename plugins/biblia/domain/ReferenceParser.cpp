#include "ReferenceParser.h"

#include "BookNames.h"
#include "SearchText.h"

#include <QRegularExpression>

namespace fourclip::biblia::ReferenceParser {

namespace {

constexpr qsizetype MinPrefixLength = 3;
const QString PreferredOnTie = QStringLiteral("JHN"); // "Jo" sem acento é João, não Jó

const QRegularExpression &grammar()
{
    static const QRegularExpression Pattern(
        QStringLiteral("^\\s*([1-4]?\\s*\\p{L}[\\p{L}.\\s]*?)\\s*([0-9]{1,3})"
                       "(?:\\s*[.:]\\s*([0-9]{1,3})(?:\\s*[-–—]\\s*([0-9]{1,3}))?)?\\s*$"),
        QRegularExpression::UseUnicodePropertiesOption);
    return Pattern;
}

QString compactKey(const QString &text)
{
    return plugincommon::SearchText::normalize(text).remove(QLatin1Char(' '));
}

bool sameText(const QString &a, const QString &b)
{
    return a.compare(b, Qt::CaseInsensitive) == 0;
}

const Book *exactMatch(const QString &key, const QList<Book> &books)
{
    for (const Book &book : books) {
        if (sameText(key, BookNames::abbreviation(book)) || sameText(key, book.name) || sameText(key, book.code))
            return &book;
    }
    return nullptr;
}

const Book *plainMatch(const QString &key, const QList<Book> &books)
{
    const QString compact = compactKey(key);
    const Book *found = nullptr;
    for (const Book &book : books) {
        const bool matches = compact == compactKey(BookNames::abbreviation(book)) || compact == compactKey(book.name)
            || compact == compactKey(book.code);
        if (matches && (!found || book.code == PreferredOnTie))
            found = &book;
    }
    return found;
}

const Book *prefixMatch(const QString &key, const QList<Book> &books)
{
    const QString compact = compactKey(key);
    if (compact.size() < MinPrefixLength)
        return nullptr;
    for (const Book &book : books) {
        if (compactKey(book.name).startsWith(compact))
            return &book;
    }
    return nullptr;
}

const Book *findBook(const QString &typed, const QList<Book> &books)
{
    const QString key = QString(typed).remove(QLatin1Char('.')).simplified();
    if (key.isEmpty())
        return nullptr;
    if (const Book *book = exactMatch(key, books))
        return book;
    if (const Book *book = plainMatch(key, books))
        return book;
    return prefixMatch(key, books);
}

} // namespace

std::optional<ParsedReference> parse(const QString &text, const QList<Book> &books)
{
    const QRegularExpressionMatch match = grammar().match(text);
    if (!match.hasMatch())
        return std::nullopt;
    const Book *book = findBook(match.captured(1), books);
    const int chapter = match.captured(2).toInt();
    if (!book || !book->chapters.contains(chapter))
        return std::nullopt;
    ParsedReference reference{book->code, chapter, 0, 0};
    if (match.captured(3).isEmpty())
        return reference;
    reference.start = match.captured(3).toInt();
    reference.end = match.captured(4).isEmpty() ? reference.start : match.captured(4).toInt();
    if (reference.start < 1 || reference.start > reference.end)
        return std::nullopt;
    return reference;
}

} // namespace fourclip::biblia::ReferenceParser
