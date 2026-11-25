#include "HymnalState.h"

#include "StanzaPosition.h"

namespace fourclip::meuhinario::HymnalState {

namespace {

QVariant orNull(bool present, const QVariant &value)
{
    return present ? value : QVariant::fromValue(nullptr);
}

// Hino que sumiu do cache: os dados vêm nulos (a posição na fila continua valendo).
QVariantMap queueItem(const Hymn *hymn, bool current)
{
    return {{QStringLiteral("hymnal"), orNull(hymn != nullptr, hymn ? hymn->hymnalName : QString())},
            {QStringLiteral("number"), orNull(hymn != nullptr, hymn ? hymn->number : 0)},
            {QStringLiteral("title"), orNull(hymn != nullptr, hymn ? hymn->name : QString())},
            {QStringLiteral("current"), current}};
}

QVariantList queueOf(const Presentation &show, KnownHymns &known)
{
    QVariantList queue;
    for (int hymnId : show.queue())
        queue.append(queueItem(known.find(hymnId), hymnId == show.hymn().id));
    return queue;
}

} // namespace

QVariantMap of(const Source &source, KnownHymns &known)
{
    Q_ASSERT(source.show);
    const Presentation &show = *source.show;
    const Hymn &hymn = show.hymn();
    const bool hasHymn = hymn.id > 0;
    const StanzaPosition position = StanzaPosition::of(hymn, show.verse());
    return {{QStringLiteral("presentation"), source.presentation},
            {QStringLiteral("input"), source.input},
            {QStringLiteral("hymnal"), orNull(hasHymn, hymn.hymnalName)},
            {QStringLiteral("number"), orNull(hasHymn, hymn.number)},
            {QStringLiteral("title"), orNull(hasHymn, hymn.name)},
            {QStringLiteral("stanza"), position.stanza},
            {QStringLiteral("stanzas"), position.stanzas},
            {QStringLiteral("chorus"), position.chorus},
            {QStringLiteral("end"), hasHymn && position.end},
            {QStringLiteral("text"), position.firstLine},
            {QStringLiteral("lines"), position.lines},
            {QStringLiteral("hidden"), !hasHymn || !show.visible()},
            {QStringLiteral("queue"), queueOf(show, known)}};
}

} // namespace fourclip::meuhinario::HymnalState
