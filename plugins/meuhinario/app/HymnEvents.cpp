#include "HymnEvents.h"

#include "PluginHost.h"
#include "StanzaPosition.h"

#include <QCoreApplication>

namespace fourclip::meuhinario {

namespace {

// Contexto explícito (QT_TRANSLATE_NOOP): o lupdate grava o mesmo que o translate procura.
QString translated(const char *text)
{
    return QCoreApplication::translate("MeuHinario", text);
}

} // namespace

HymnEvents::HymnEvents(plugin::PluginHost *host)
    : m_host(host)
{
}

plugin::Event HymnEvents::declaration()
{
    plugin::Event event;
    event.name = HymnChanged;
    event.label = translated(QT_TRANSLATE_NOOP("MeuHinario", "Hino ou estrofe mudou"));
    event.when = translated(QT_TRANSLATE_NOOP("MeuHinario", "Quando o hinário troca de hino ou de estrofe."));
    event.group = QStringLiteral("church");
    event.example = {{QStringLiteral("presentation"), QStringLiteral("main")},
                     {QStringLiteral("hymnal"), QStringLiteral("Harpa Cristã")},
                     {QStringLiteral("number"), 15},
                     {QStringLiteral("title"), translated(QT_TRANSLATE_NOOP("MeuHinario", "[Título do hino]"))},
                     {QStringLiteral("stanza"), 2},
                     {QStringLiteral("stanzas"), 4},
                     {QStringLiteral("chorus"), false},
                     {QStringLiteral("text"), translated(QT_TRANSLATE_NOOP("MeuHinario", "[Primeira linha da estrofe]"))},
                     {QStringLiteral("lines"), translated(QT_TRANSLATE_NOOP("MeuHinario", "[Estrofe inteira, uma linha por quebra]"))}};
    return event;
}

void HymnEvents::reset()
{
    m_marks.clear();
}

void HymnEvents::rememberAll(const QHash<QString, Presentation> &presentations)
{
    m_marks.clear();
    for (auto it = presentations.cbegin(); it != presentations.cend(); ++it)
        m_marks.insert(it.key(), markOf(it.value()));
}

void HymnEvents::observe(const QString &presentation, const Presentation &show)
{
    const Mark now = markOf(show);
    const auto previous = m_marks.constFind(presentation);
    const bool changed = previous != m_marks.cend() && *previous != now;
    m_marks.insert(presentation, now);
    if (!changed)
        return;
    const QVariantMap data = payload(presentation, show);
    if (!data.isEmpty())
        m_host->publishEvent(HymnChanged, data);
}

QVariantMap HymnEvents::payload(const QString &presentation, const Presentation &show)
{
    const Hymn &hymn = show.hymn();
    const StanzaPosition position = StanzaPosition::of(hymn, show.verse());
    if (hymn.id <= 0 || position.end)
        return {};
    return {{QStringLiteral("presentation"), presentation},
            {QStringLiteral("hymnal"), hymn.hymnalName},
            {QStringLiteral("number"), hymn.number},
            {QStringLiteral("title"), hymn.name},
            {QStringLiteral("stanza"), position.stanza},
            {QStringLiteral("stanzas"), position.stanzas},
            {QStringLiteral("chorus"), position.chorus},
            {QStringLiteral("text"), position.firstLine},
            {QStringLiteral("lines"), position.lines}};
}

HymnEvents::Mark HymnEvents::markOf(const Presentation &show)
{
    return {show.hymn().id, show.verse()};
}

} // namespace fourclip::meuhinario
