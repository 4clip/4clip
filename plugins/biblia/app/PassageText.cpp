#include "PassageText.h"

#include "BibleStore.h"
#include "BookNames.h"
#include "PassageRules.h"
#include "ReferenceFormat.h"

#include <algorithm>

namespace fourclip::biblia {

PassageText::PassageText(const LoadedVersions *versions, const BibleStore *store)
    : m_versions(versions)
    , m_store(store)
{
    Q_ASSERT(m_versions && m_store);
}

std::shared_ptr<const LoadedVersion> PassageText::version(const QString &id) const
{
    return id.isEmpty() ? nullptr : m_versions->get(id);
}

bool PassageText::isInstalled(const QString &id) const
{
    return !id.isEmpty() && m_store->installedVersion(id).has_value();
}

QList<Verse> PassageText::verses(const Passage &passage) const
{
    const auto loaded = version(passage.version);
    if (!loaded || !passage.isValid())
        return {};
    const QList<Verse> chapter = loaded->package.chapter(passage.book, passage.chapter);
    return PassageRules::select(chapter, passage.start, passage.end).value_or(QList<Verse>());
}

int PassageText::verseCount(const Passage &passage) const
{
    const QList<Verse> list = verses(passage);
    return int(std::count_if(list.cbegin(), list.cend(), [](const Verse &verse) { return !verse.isBlank(); }));
}

QString PassageText::bookName(const Passage &passage) const
{
    const auto loaded = version(passage.version);
    const Book *book = loaded ? loaded->package.book(passage.book) : nullptr;
    return book ? book->name : passage.book;
}

QString PassageText::abbreviation(const QString &versionId) const
{
    if (const auto loaded = version(versionId))
        return loaded->package.version().abbreviation;
    if (const auto installed = m_store->installedVersion(versionId))
        return installed->info.abbreviation;
    const QList<VersionInfo> catalog = m_store->catalog();
    const auto listed = std::find_if(catalog.cbegin(), catalog.cend(),
        [&versionId](const VersionInfo &info) { return info.id == versionId; });
    return listed != catalog.cend() ? listed->abbreviation : versionId;
}

QString PassageText::reference(const Passage &passage) const
{
    return ReferenceFormat::full(bookName(passage), passage.chapter, passage.start, passage.end);
}

QString PassageText::compact(const Passage &passage) const
{
    const auto loaded = version(passage.version);
    const Book *book = loaded ? loaded->package.book(passage.book) : nullptr;
    QString bookLabel = book ? BookNames::abbreviation(*book) : BookNames::abbreviationOf(passage.book);
    if (bookLabel.isEmpty())
        bookLabel = passage.book;
    return ReferenceFormat::compact(bookLabel, passage.chapter, passage.start, passage.end);
}

} // namespace fourclip::biblia
