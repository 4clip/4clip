#include "BiblePicker.h"

#include "BookNames.h"
#include "Passage.h"
#include "PassageRules.h"
#include "ReferenceFormat.h"
#include "ReferenceParser.h"

#include <algorithm>
#include <optional>
#include <utility>

namespace fourclip::biblia {

namespace {

// A faixa "1–1" do mockup: o primeiro registro com texto do capítulo (encaixado).
std::optional<std::pair<int, int>> firstRange(const QList<Verse> &verses)
{
    const auto whole = PassageRules::wholeChapter(verses);
    if (!whole)
        return std::nullopt;
    return PassageRules::snap(verses, whole->first, whole->first);
}

} // namespace

BiblePicker::BiblePicker(QObject *parent)
    : QObject(parent)
    , m_books(new BookListModel(this))
    , m_verses(new VerseListModel(this))
{
}

void BiblePicker::setLibrary(QObject *library)
{
    auto *versions = qobject_cast<LoadedVersions *>(library);
    if (versions == m_library)
        return;
    if (m_library)
        disconnect(m_library.data(), nullptr, this, nullptr);
    m_library = versions;
    if (m_library) {
        connect(m_library.data(), &LoadedVersions::loaded, this, &BiblePicker::versionArrived);
        connect(m_library.data(), &LoadedVersions::failed, this, &BiblePicker::versionArrived);
    }
    emit libraryChanged();
    adaptToVersion();
}

void BiblePicker::setVersionId(const QString &id)
{
    if (id == m_selection.version)
        return;
    m_selection.version = id;
    adaptToVersion();
}

void BiblePicker::setBookCode(const QString &code)
{
    const auto loaded = package();
    const Book *book = loaded ? loaded->package.book(code) : nullptr;
    if (!book || code == m_selection.book || book->chapters.isEmpty())
        return;
    m_selection.book = code;
    m_selection.chapter = book->chapters.constFirst();
    showChapter(0, 0);
}

void BiblePicker::setChapter(int chapter)
{
    const Book *book = currentBook();
    if (!book || chapter == m_selection.chapter || !book->chapters.contains(chapter))
        return;
    m_selection.chapter = chapter;
    showChapter(0, 0);
}

void BiblePicker::setStart(int start)
{
    clearHint();
    applyRange(start, std::max(start, m_selection.end));
    notify();
}

void BiblePicker::setEnd(int end)
{
    clearHint();
    applyRange(std::min(m_selection.start, end), end);
    notify();
}

void BiblePicker::setCurrent(int verse)
{
    const QList<Verse> &verses = m_verses->verses();
    const auto record = std::find_if(verses.cbegin(), verses.cend(), [verse](const Verse &each) { return each.contains(verse); });
    if (record == verses.cend() || record->isBlank() || record->number < m_selection.start || record->end > m_selection.end)
        return;
    m_selection.current = record->number;
    m_verses->setRange(m_selection.start, m_selection.end, m_selection.current);
    notify();
}

QVariantList BiblePicker::chapters() const
{
    QVariantList list;
    if (const Book *book = currentBook()) {
        for (int number : book->chapters)
            list.append(number);
    }
    return list;
}

int BiblePicker::chapterCount() const
{
    const Book *book = currentBook();
    return book ? int(book->chapters.size()) : 0;
}

int BiblePicker::verseCount() const
{
    const QList<Verse> &verses = m_verses->verses();
    return int(std::count_if(verses.cbegin(), verses.cend(), [](const Verse &verse) { return !verse.isBlank(); }));
}

QString BiblePicker::bookName() const
{
    const Book *book = currentBook();
    return book ? book->name : QString();
}

QString BiblePicker::reference() const
{
    return valid() ? ReferenceFormat::full(bookName(), m_selection.chapter, m_selection.start, m_selection.end) : QString();
}

QString BiblePicker::compactReference() const
{
    const Book *book = currentBook();
    if (!book || !valid())
        return {};
    return ReferenceFormat::compact(BookNames::abbreviation(*book), m_selection.chapter, m_selection.start, m_selection.end);
}

bool BiblePicker::valid() const
{
    return currentBook() && PassageRules::select(m_verses->verses(), m_selection.start, m_selection.end).has_value();
}

bool BiblePicker::loading() const
{
    return m_library && m_library->isLoading(m_selection.version);
}

bool BiblePicker::goTo(const QString &text)
{
    const auto loaded = package();
    std::optional<ParsedReference> parsed;
    if (loaded)
        parsed = ReferenceParser::parse(text, loaded->package.books());
    std::optional<std::pair<int, int>> range;
    if (parsed) {
        const QList<Verse> verses = loaded->package.chapter(parsed->book, parsed->chapter);
        range = parsed->isWholeChapter() ? PassageRules::wholeChapter(verses)
                                         : PassageRules::snap(verses, parsed->start, parsed->end);
    }
    if (!parsed || !range) {
        m_hint.clear();
        m_error = true;
        notify();
        return false;
    }
    m_selection.book = parsed->book;
    m_selection.chapter = parsed->chapter;
    showChapter(range->first, range->second);
    m_hint = tr("Entendido: %1").arg(reference());
    notify();
    return true;
}

void BiblePicker::pickVerse(int number)
{
    const QList<Verse> &verses = m_verses->verses();
    const auto record = std::find_if(verses.cbegin(), verses.cend(), [number](const Verse &each) { return each.contains(number); });
    if (record == verses.cend() || record->isBlank())
        return;
    clearHint();
    if (record->number >= m_selection.start && record->end <= m_selection.end)
        m_selection.current = record->number;
    else
        applyRange(record->number, record->end);
    m_verses->setRange(m_selection.start, m_selection.end, m_selection.current);
    notify();
}

QVariantMap BiblePicker::passage() const
{
    if (!valid())
        return {};
    QVariantMap map = Passage{m_selection.version, m_selection.book, m_selection.chapter, m_selection.start,
                              m_selection.end}.toMap();
    map.insert(QStringLiteral("verse"), m_selection.current);
    return map;
}

std::shared_ptr<const LoadedVersion> BiblePicker::package() const
{
    return m_library && !m_selection.version.isEmpty() ? m_library->get(m_selection.version) : nullptr;
}

const Book *BiblePicker::currentBook() const
{
    const auto loaded = package();
    return loaded ? loaded->package.book(m_selection.book) : nullptr;
}

void BiblePicker::versionArrived(const QString &id)
{
    if (id == m_selection.version)
        adaptToVersion();
}

// Mantém livro, capítulo e faixa se existem na versão; senão o primeiro livro, capítulo 1–1.
void BiblePicker::adaptToVersion()
{
    const auto loaded = package();
    if (!loaded) {
        if (m_library && !m_selection.version.isEmpty())
            m_library->load(m_selection.version); // não faz nada se já está carregando
        m_books->setBooks({});
        m_verses->setVerses({});
        notify();
        return;
    }
    m_books->setBooks(loaded->package.books());
    const Book *book = currentBook();
    if (!book || !book->chapters.contains(m_selection.chapter)) {
        book = loaded->package.books().isEmpty() ? nullptr : &loaded->package.books().constFirst();
        m_selection.book = book ? book->code : QString();
        m_selection.chapter = book && !book->chapters.isEmpty() ? book->chapters.constFirst() : 0;
        showChapter(0, 0);
        return;
    }
    showChapter(m_selection.start, m_selection.end);
}

// Lista do capítulo e faixa start–end (0: a "1–1" do mockup); o atual vai para o começo.
void BiblePicker::showChapter(int start, int end)
{
    clearHint();
    const auto loaded = package();
    m_verses->setVerses(loaded ? loaded->package.chapter(m_selection.book, m_selection.chapter) : QList<Verse>());
    if (start <= 0 || !applyRange(start, end)) {
        const auto range = firstRange(m_verses->verses());
        m_selection.start = range ? range->first : 0;
        m_selection.end = range ? range->second : 0;
        m_selection.current = m_selection.start;
    }
    m_verses->setRange(m_selection.start, m_selection.end, m_selection.current);
    notify();
}

// Encaixa a faixa; o atual fica se ainda está dentro, senão vai para o começo. false: nada muda.
bool BiblePicker::applyRange(int start, int end)
{
    const auto range = PassageRules::snap(m_verses->verses(), start, end);
    if (!range)
        return false;
    m_selection.start = range->first;
    m_selection.end = range->second;
    if (m_selection.current < m_selection.start || m_selection.current > m_selection.end)
        m_selection.current = m_selection.start;
    m_verses->setRange(m_selection.start, m_selection.end, m_selection.current);
    return true;
}

void BiblePicker::clearHint()
{
    m_hint.clear();
    m_error = false;
}

void BiblePicker::notify()
{
    const Snapshot now{m_selection, m_hint, m_error, package() != nullptr, loading()};
    if (now == m_notified)
        return;
    m_notified = now;
    emit changed();
}

} // namespace fourclip::biblia
