#include "HymnSearch.h"

#include <algorithm>
#include <tuple>

namespace take::meuhinario {

namespace {

auto repertoireKey(const Hymn &hymn)
{
    const int position = hymn.position > 0 ? hymn.position : hymn.number;
    return std::tuple(hymn.hymnalId, position, hymn.number, hymn.id);
}

} // namespace

HymnSearch::HymnSearch(const QList<Hymn> &hymns)
{
    m_entries.reserve(hymns.size());
    for (const Hymn &hymn : hymns)
        m_entries.append({hymn, QString::number(hymn.number), normalize(hymn.name), normalize(hymn.lyric)});
    std::sort(m_entries.begin(), m_entries.end(),
        [](const Entry &a, const Entry &b) { return repertoireKey(a.hymn) < repertoireKey(b.hymn); });
}

QList<Hymn> HymnSearch::find(const HymnFilter &filter) const
{
    const QString trimmed = filter.text.trimmed();
    const bool byNumber = isNumberQuery(trimmed);
    const QString needle = byNumber ? trimmed : normalize(trimmed);
    const auto matches = byNumber ? &HymnSearch::matchesNumber : &HymnSearch::matchesText;
    QList<Hymn> found;
    for (const Entry &entry : m_entries) {
        if (passesFilter(entry, filter) && matches(entry, needle))
            found.append(entry.hymn);
    }
    return found;
}

QString HymnSearch::normalize(const QString &text)
{
    const QString decomposed = text.normalized(QString::NormalizationForm_D);
    QString plain;
    plain.reserve(decomposed.size());
    for (const QChar c : decomposed) {
        if (c.category() == QChar::Mark_NonSpacing)
            continue;
        plain.append(c.isLetterOrNumber() ? c.toCaseFolded() : QLatin1Char(' '));
    }
    return plain.simplified();
}

bool HymnSearch::isNumberQuery(const QString &text)
{
    return !text.isEmpty() && std::all_of(text.cbegin(), text.cend(), [](QChar c) { return c.isDigit(); });
}

bool HymnSearch::passesFilter(const Entry &entry, const HymnFilter &filter)
{
    if (filter.hymnalId > 0 && entry.hymn.hymnalId != filter.hymnalId)
        return false;
    return !filter.favoritesOnly || entry.hymn.favorite;
}

bool HymnSearch::matchesNumber(const Entry &entry, const QString &digits)
{
    return entry.number.startsWith(digits);
}

bool HymnSearch::matchesText(const Entry &entry, const QString &needle)
{
    return needle.isEmpty() || entry.name.contains(needle) || entry.lyric.contains(needle);
}

} // namespace take::meuhinario
