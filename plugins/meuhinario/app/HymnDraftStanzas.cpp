#include "HymnDraftStanzas.h"

#include "HymnBrowser.h"
#include "StanzaPosition.h"

namespace fourclip::meuhinario {

namespace {

const QString VerseKey = QStringLiteral("verse");
const QString CurrentKey = QStringLiteral("current");

// Posição de `verse` na lista de estrofes; -1 se não está nela.
int indexOf(const QVariantList &stanzas, int verse)
{
    for (int index = 0; index < stanzas.size(); ++index) {
        if (stanzas.at(index).toMap().value(VerseKey).toInt() == verse)
            return index;
    }
    return -1;
}

} // namespace

HymnDraftStanzas::HymnDraftStanzas(QObject *parent)
    : QObject(parent)
{
}

QVariantList HymnDraftStanzas::stanzas() const
{
    if (!m_hymn)
        return {};
    QVariantList result = HymnBrowser::stanzasOf(*m_hymn);
    for (QVariant &item : result) {
        QVariantMap stanza = item.toMap();
        stanza.insert(CurrentKey, stanza.value(VerseKey).toInt() == m_verse);
        item = stanza;
    }
    return result;
}

QString HymnDraftStanzas::hymnTitle() const
{
    return m_hymn ? tr("Hino %1 · ESTROFES").arg(m_hymn->number) : QString();
}

// Conta como o operador (StanzaPosition): o refrão não é estrofe; "com coro" quando o hino tem.
QString HymnDraftStanzas::position() const
{
    if (!m_hymn || indexOf(stanzas(), m_verse) < 0)
        return {};
    const StanzaPosition at = StanzaPosition::of(*m_hymn, m_verse);
    if (at.chorus)
        return tr("Coro");
    if (StanzaPosition::verseOfChorus(*m_hymn) >= 0)
        return tr("%1ª estrofe de %2 · com coro").arg(at.stanza).arg(at.stanzas);
    return tr("%1ª estrofe de %2").arg(at.stanza).arg(at.stanzas);
}

void HymnDraftStanzas::show(const std::optional<Hymn> &hymn, int verse)
{
    if (m_hymn == hymn && m_verse == verse)
        return;
    m_hymn = hymn;
    m_verse = verse;
    emit changed();
}

void HymnDraftStanzas::retranslate()
{
    if (m_hymn)
        emit changed();
}

int HymnDraftStanzas::firstVerse() const
{
    const QVariantList all = stanzas();
    return indexOf(all, m_verse) > 0 ? all.constFirst().toMap().value(VerseKey).toInt() : -1;
}

// O refrão conta como item (a lista tem "Coro"), como nas setas do mockup.
int HymnDraftStanzas::neighbour(int delta) const
{
    const QVariantList all = stanzas();
    const int index = indexOf(all, m_verse);
    const int target = index + delta;
    if (index < 0 || target < 0 || target >= all.size())
        return -1;
    return all.at(target).toMap().value(VerseKey).toInt();
}

} // namespace fourclip::meuhinario
