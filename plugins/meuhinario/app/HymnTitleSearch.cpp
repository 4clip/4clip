#include "HymnTitleSearch.h"

#include "Actions.h"
#include "HymnSearch.h"
#include "HymnalFilter.h"

#include <algorithm>

namespace fourclip::meuhinario {

namespace {

enum Rank { SameNumber, TitleStarts, TitleContains, NumberStarts };

struct Found
{
    int rank = 0;
    const Hymn *hymn = nullptr;
};

Hymn withoutLyric(Hymn hymn)
{
    hymn.lyric.clear();
    return hymn;
}

QVariantMap resultOf(const Hymn &hymn)
{
    return {{QStringLiteral("hymnal"), hymn.hymnalName},
            {QStringLiteral("number"), hymn.number},
            {QStringLiteral("title"), hymn.name}};
}

} // namespace

HymnTitleSearch::HymnTitleSearch(const LibraryStore *store)
    : m_store(store)
{
    Q_ASSERT(store);
}

HymnTitleSearch::Request HymnTitleSearch::requestFrom(const QVariantMap &params)
{
    bool ok = false;
    const int limit = params.value(Actions::LimitParam).toString().trimmed().toInt(&ok);
    return {params.value(Actions::QueryParam).toString().trimmed(), params.value(Actions::HymnalParam).toString().trimmed(),
            ok && limit > 0 ? std::min(limit, MaxLimit) : DefaultLimit};
}

QVariantList HymnTitleSearch::find(const Request &request)
{
    const QString needle = HymnSearch::normalize(request.query);
    if (needle.isEmpty() || request.limit <= 0)
        return {};
    refresh();
    bool isNumber = false;
    const int number = needle.toInt(&isNumber); // "015" vale 15
    const HymnalFilter hymnal(request.hymnal, m_hymnals);
    QList<Found> found;
    for (const Entry &entry : std::as_const(m_entries)) {
        const int rank = hymnal.accepts(entry.hymn) ? rankOf(entry, needle, isNumber ? number : 0) : -1;
        if (rank >= 0)
            found.append({rank, &entry.hymn});
    }
    std::stable_sort(found.begin(), found.end(), [](const Found &a, const Found &b) { return a.rank < b.rank; });
    QVariantList results;
    for (qsizetype i = 0; i < found.size() && i < request.limit; ++i)
        results.append(resultOf(*found.at(i).hymn));
    return results;
}

void HymnTitleSearch::refresh()
{
    if (m_revision == m_store->revision())
        return;
    m_entries.clear();
    for (const Hymn &hymn : m_store->allHymns())
        m_entries.append({withoutLyric(hymn), HymnSearch::normalize(hymn.name)});
    m_hymnals = m_store->hymnals();
    m_revision = m_store->revision();
}

int HymnTitleSearch::rankOf(const Entry &entry, const QString &needle, int number)
{
    const int hymnNumber = entry.hymn.number;
    if (number > 0 && hymnNumber == number)
        return SameNumber;
    if (entry.title.startsWith(needle))
        return TitleStarts;
    if (entry.title.contains(needle))
        return TitleContains;
    if (number > 0 && QString::number(hymnNumber).startsWith(QString::number(number)))
        return NumberStarts;
    return -1;
}

} // namespace fourclip::meuhinario
