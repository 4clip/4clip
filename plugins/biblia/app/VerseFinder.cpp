#include "VerseFinder.h"

#include "Passage.h"
#include "ReferenceFormat.h"

#include <algorithm>

namespace fourclip::biblia {

namespace {

QList<VerseSearchModel::Row> rowsOf(const SearchPage &page, const BiblePackage &package)
{
    QList<VerseSearchModel::Row> rows;
    for (const VerseHit &hit : page.hits) {
        const Book *book = package.book(hit.book);
        const QList<Verse> chapter = package.chapter(hit.book, hit.chapter);
        const auto verse = std::find_if(chapter.cbegin(), chapter.cend(),
            [&hit](const Verse &each) { return each.number == hit.number; });
        const QString name = book ? book->name : hit.book;
        rows.append({ReferenceFormat::full(name, hit.chapter, hit.number, hit.end),
                     verse != chapter.cend() ? verse->text : QString(), hit.book, hit.chapter, hit.number, hit.end});
    }
    return rows;
}

} // namespace

VerseFinder::VerseFinder(QObject *parent)
    : QObject(parent)
    , m_results(new VerseSearchModel(this))
{
    m_delay.setSingleShot(true);
    m_delay.setInterval(DelayMs);
    connect(&m_delay, &QTimer::timeout, this, &VerseFinder::search);
}

void VerseFinder::setLibrary(QObject *library)
{
    auto *versions = qobject_cast<LoadedVersions *>(library);
    if (versions == m_library)
        return;
    if (m_library)
        disconnect(m_library.data(), nullptr, this, nullptr);
    m_library = versions;
    if (m_library)
        connect(m_library.data(), &LoadedVersions::loaded, this, &VerseFinder::versionArrived);
    emit libraryChanged();
    search();
}

void VerseFinder::setVersionId(const QString &id)
{
    if (id == m_version)
        return;
    m_version = id;
    emit versionIdChanged();
    search();
}

void VerseFinder::setQuery(const QString &query)
{
    if (query == m_query)
        return;
    m_query = query;
    emit queryChanged();
    m_delay.start(); // recomeça a cada tecla
}

QVariantMap VerseFinder::passageAt(int row) const
{
    if (row < 0 || row >= m_results->count())
        return {};
    const VerseSearchModel::Row hit = m_results->at(row);
    QVariantMap map = Passage{m_version, hit.book, hit.chapter, hit.number, hit.end}.toMap();
    map.insert(QStringLiteral("verse"), hit.number);
    return map;
}

void VerseFinder::search()
{
    m_delay.stop();
    const auto loaded = m_library && !m_version.isEmpty() ? m_library->get(m_version) : nullptr;
    if (!loaded && m_library && !m_version.isEmpty())
        m_library->load(m_version); // volta por `loaded`
    const SearchPage page = loaded ? loaded->search.find(m_query) : SearchPage();
    const int before = m_results->count();
    const bool hadMore = m_hasMore;
    m_results->setRows(loaded ? rowsOf(page, loaded->package) : QList<VerseSearchModel::Row>());
    m_hasMore = page.hasMore;
    if (before != m_results->count() || hadMore != m_hasMore)
        emit resultsChanged();
}

void VerseFinder::versionArrived(const QString &id)
{
    if (id == m_version)
        search();
}

} // namespace fourclip::biblia
