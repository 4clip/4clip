#include "PassageRules.h"

namespace fourclip::biblia::PassageRules {

namespace {

// Primeiro registro que termina em `start` ou depois; -1 se não há.
qsizetype firstIndexFrom(const QList<Verse> &chapter, int start)
{
    for (qsizetype i = 0; i < chapter.size(); ++i) {
        if (chapter.at(i).end >= start)
            return i;
    }
    return -1;
}

// Último registro que começa em `end` ou antes; -1 se não há.
qsizetype lastIndexUntil(const QList<Verse> &chapter, int end)
{
    for (qsizetype i = chapter.size() - 1; i >= 0; --i) {
        if (chapter.at(i).number <= end)
            return i;
    }
    return -1;
}

} // namespace

std::optional<QList<Verse>> select(const QList<Verse> &chapter, int start, int end)
{
    QList<Verse> verses;
    for (const Verse &verse : chapter) {
        if (verse.number >= start && verse.end <= end)
            verses.append(verse);
    }
    if (verses.isEmpty() || verses.first().isBlank() || verses.last().isBlank())
        return std::nullopt;
    if (verses.first().number != start || verses.last().end != end)
        return std::nullopt;
    return verses;
}

std::optional<std::pair<int, int>> snap(const QList<Verse> &chapter, int start, int end)
{
    if (start > end)
        return std::nullopt;
    qsizetype first = firstIndexFrom(chapter, start);
    qsizetype last = lastIndexUntil(chapter, end);
    if (first < 0 || last < 0)
        return std::nullopt;
    while (first <= last && chapter.at(first).isBlank())
        ++first;
    while (last >= first && chapter.at(last).isBlank())
        --last;
    if (first > last)
        return std::nullopt;
    return std::pair(chapter.at(first).number, chapter.at(last).end);
}

std::optional<std::pair<int, int>> wholeChapter(const QList<Verse> &chapter)
{
    if (chapter.isEmpty())
        return std::nullopt;
    return snap(chapter, chapter.first().number, chapter.last().end);
}

} // namespace fourclip::biblia::PassageRules
