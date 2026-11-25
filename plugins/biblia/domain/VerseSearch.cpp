#include "VerseSearch.h"

#include "SearchText.h"

namespace fourclip::biblia {

VerseSearch::VerseSearch(const BiblePackage &package)
{
    for (const Book &book : package.books()) {
        for (int chapter : book.chapters) {
            for (const Verse &verse : package.chapter(book.code, chapter)) {
                if (verse.isBlank())
                    continue;
                const VerseHit hit{book.code, chapter, verse.number, verse.end};
                m_entries.append(Entry{hit, plugincommon::SearchText::normalize(verse.text)});
            }
        }
    }
}

SearchPage VerseSearch::find(const QString &text, int limit) const
{
    SearchPage page;
    const QString needle = plugincommon::SearchText::normalize(text);
    if (needle.isEmpty() || limit <= 0)
        return page;
    for (const Entry &entry : m_entries) {
        if (!entry.text.contains(needle))
            continue;
        if (page.hits.size() == limit) {
            page.hasMore = true;
            break;
        }
        page.hits.append(entry.hit);
    }
    return page;
}

} // namespace fourclip::biblia
