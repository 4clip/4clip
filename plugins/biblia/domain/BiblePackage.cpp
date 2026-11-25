#include "BiblePackage.h"

#include <utility>

namespace fourclip::biblia {

namespace {

int countVerses(const QHash<QString, BiblePackage::Chapters> &chapters)
{
    int count = 0;
    for (const BiblePackage::Chapters &book : chapters) {
        for (const QList<Verse> &verses : book) {
            for (const Verse &verse : verses)
                count += verse.isBlank() ? 0 : 1;
        }
    }
    return count;
}

} // namespace

BiblePackage::BiblePackage(VersionInfo version, QList<Book> books, QHash<QString, Chapters> chapters)
    : m_version(std::move(version))
    , m_books(std::move(books))
    , m_chapters(std::move(chapters))
    , m_verseCount(countVerses(m_chapters))
{
}

const Book *BiblePackage::book(const QString &code) const
{
    for (const Book &candidate : m_books) {
        if (candidate.code == code)
            return &candidate;
    }
    return nullptr;
}

QList<Verse> BiblePackage::chapter(const QString &code, int number) const
{
    return m_chapters.value(code).value(number);
}

} // namespace fourclip::biblia
