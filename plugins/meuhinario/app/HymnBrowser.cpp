#include "HymnBrowser.h"

#include "HymnSearch.h"
#include "Slides.h"

#include <QCoreApplication>

namespace fourclip::meuhinario {

namespace {

constexpr int OnlineDelayMs = 350;
constexpr int MaxResults = 200;
constexpr int StanzaLines = 6; // uma estrofe inteira por bloco na lista de estrofes
constexpr int FavoritesFilter = -1;

} // namespace

HymnBrowser::HymnBrowser(HymnSource *source, MeuHinarioClient *client, LibraryStore *store, QObject *parent)
    : QObject(parent)
    , m_source(source)
    , m_client(client)
    , m_store(store)
{
    m_onlineDelay.setSingleShot(true);
    m_onlineDelay.setInterval(OnlineDelayMs);
    connect(&m_onlineDelay, &QTimer::timeout, this, &HymnBrowser::searchOnline);
    refresh();
}

void HymnBrowser::setQuery(const QString &query)
{
    if (m_query == query)
        return;
    m_query = query;
    emit queryChanged();
    refresh();
}

void HymnBrowser::setHymnal(int hymnal)
{
    if (m_hymnal == hymnal)
        return;
    m_hymnal = hymnal;
    emit queryChanged();
    refresh();
}

void HymnBrowser::refresh()
{
    m_online.clear();
    searchLocal();
    m_onlineDelay.start(); // o catálogo público responde mesmo sem conta
}

void HymnBrowser::open(int hymnId)
{
    const auto found = m_online.constFind(hymnId);
    if (found != m_online.cend()) {
        m_store->upsertHymn(*found); // aberto: passa a valer sem internet
        m_opened = describe(*found);
        emit openedChanged();
        return;
    }
    m_source->fetch(hymnId, this, [this](std::optional<Hymn> hymn) {
        m_opened = hymn ? describe(*hymn) : QVariantMap();
        emit openedChanged();
    });
}

void HymnBrowser::searchLocal()
{
    const HymnFilter filter{m_query.trimmed(), m_hymnal > 0 ? m_hymnal : 0, m_hymnal == FavoritesFilter};
    m_local = HymnSearch(m_store->allHymns()).find(filter);
    publish(m_local);
}

void HymnBrowser::searchOnline()
{
    const int round = ++m_round;
    m_searchingOnline = true;
    emit resultsChanged();
    HymnQuery query;
    query.text = m_query.trimmed();
    query.hymnalId = m_hymnal > 0 ? m_hymnal : 0;
    query.favoritesOnly = m_hymnal == FavoritesFilter;
    m_client->hymns(query, this, [this, round](const ApiResult<HymnPage> &result) {
        if (round != m_round)
            return;
        m_searchingOnline = false;
        if (result.ok()) {
            for (const Hymn &hymn : result.value.hymns)
                m_online.insert(hymn.id, hymn);
        }
        QList<Hymn> merged = m_local;
        for (const Hymn &hymn : std::as_const(m_online)) {
            const bool known = std::any_of(m_local.cbegin(), m_local.cend(),
                                           [&](const Hymn &local) { return local.id == hymn.id; });
            if (!known)
                merged.append(hymn);
        }
        publish(merged);
    });
}

void HymnBrowser::publish(const QList<Hymn> &hymns)
{
    m_results.clear();
    const QHash<int, QString> descriptions = hymnalDescriptions();
    for (const Hymn &hymn : hymns) {
        if (m_results.size() >= MaxResults)
            break;
        m_results.append(QVariantMap{{QStringLiteral("id"), hymn.id},
                                     {QStringLiteral("number"), hymn.number},
                                     {QStringLiteral("name"), hymn.name},
                                     {QStringLiteral("hymnalName"), hymn.hymnalName},
                                     {QStringLiteral("hymnalDescription"), descriptions.value(hymn.hymnalId)}});
    }
    emit resultsChanged();
}

// Descrição de cada hinário da conta, pelo id: separa nos resultados hinários de mesmo nome.
QHash<int, QString> HymnBrowser::hymnalDescriptions() const
{
    QHash<int, QString> descriptions;
    for (const Hymnal &hymnal : m_store->hymnals()) {
        if (!hymnal.title.trimmed().isEmpty())
            descriptions.insert(hymnal.id, hymnal.title.trimmed());
    }
    return descriptions;
}

QVariantList HymnBrowser::stanzasOf(const Hymn &hymn)
{
    QVariantList result;
    int verseNumber = 0;
    int lastVerse = -1;
    for (const Slide &slide : Slides::create(hymn.lyric, StanzaLines)) {
        if (slide.end || slide.verse == lastVerse)
            continue;
        lastVerse = slide.verse;
        const QString tag = slide.chorus ? tr("Coro") : tr("%1ª estrofe").arg(++verseNumber);
        result.append(QVariantMap{{QStringLiteral("tag"), tag},
                                  {QStringLiteral("chorus"), slide.chorus},
                                  {QStringLiteral("verse"), slide.verse},
                                  {QStringLiteral("preview"), slide.text.section(QLatin1Char('\n'), 0, 1)}});
    }
    return result;
}

QVariantMap HymnBrowser::describe(const Hymn &hymn)
{
    return {{QStringLiteral("id"), hymn.id},
            {QStringLiteral("number"), hymn.number},
            {QStringLiteral("name"), hymn.name},
            {QStringLiteral("hymnalName"), hymn.hymnalName},
            {QStringLiteral("stanzas"), stanzasOf(hymn)}};
}

} // namespace fourclip::meuhinario
