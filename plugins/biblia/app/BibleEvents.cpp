#include "BibleEvents.h"

#include "PluginHost.h"
#include "ReferenceFormat.h"

#include <QCoreApplication>

#include <algorithm>

namespace fourclip::biblia {

namespace {

// Contexto explícito (QT_TRANSLATE_NOOP): o lupdate grava o mesmo que o translate procura.
QString translated(const char *text)
{
    return QCoreApplication::translate("Biblia", text);
}

} // namespace

BibleEvents::BibleEvents(plugin::PluginHost *host)
    : m_host(host)
{
    Q_ASSERT(m_host);
}

plugin::Event BibleEvents::declaration()
{
    plugin::Event event;
    event.name = BibleChanged;
    event.label = translated(QT_TRANSLATE_NOOP("Biblia", "Versículo mudou"));
    event.when = translated(QT_TRANSLATE_NOOP("Biblia", "Quando a Bíblia mostra outra passagem ou outro versículo."));
    event.group = QStringLiteral("church");
    event.example = {{QStringLiteral("version"), QStringLiteral("BPM")},
                     {QStringLiteral("reference"), QStringLiteral("João 3:16")},
                     {QStringLiteral("book"), QStringLiteral("JHN")},
                     {QStringLiteral("chapter"), 3},
                     {QStringLiteral("verse"), 16},
                     {QStringLiteral("text"), translated(QT_TRANSLATE_NOOP("Biblia", "[Texto do versículo]"))}};
    return event;
}

void BibleEvents::remember(const BibleReading &reading)
{
    m_mark = markOf(reading);
}

void BibleEvents::observe(const BibleReading &reading, const PassageText &text)
{
    const Mark now = markOf(reading);
    if (!m_mark || *m_mark == now)
        return;
    const bool waitingForText = now.passage.isValid() && !text.version(now.passage.version)
        && text.isInstalled(now.passage.version);
    if (waitingForText)
        return; // publica quando a versão carregar
    m_mark = now;
    const QVariantMap data = payload(reading, text);
    if (!data.isEmpty())
        m_host->publishEvent(BibleChanged, data);
}

QVariantMap BibleEvents::payload(const BibleReading &reading, const PassageText &text)
{
    const Passage &passage = reading.passage();
    const QList<Verse> verses = text.verses(passage);
    const auto verse = std::find_if(verses.cbegin(), verses.cend(),
        [&reading](const Verse &each) { return each.contains(reading.verse()); });
    if (verse == verses.cend() || verse->isBlank())
        return {};
    return {{QStringLiteral("version"), text.abbreviation(passage.version)},
            {QStringLiteral("reference"),
             ReferenceFormat::full(text.bookName(passage), passage.chapter, verse->number, verse->end)},
            {QStringLiteral("book"), passage.book},
            {QStringLiteral("chapter"), passage.chapter},
            {QStringLiteral("verse"), verse->number},
            {QStringLiteral("text"), verse->text}};
}

} // namespace fourclip::biblia
