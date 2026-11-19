#include "HymnCommands.h"

#include "Actions.h"
#include "PresentationHub.h"
#include "StanzaPosition.h"

#include <algorithm>

namespace take::meuhinario {

namespace {

QString param(const QVariantMap &params, const QString &key)
{
    return params.value(key).toString().trimmed();
}

} // namespace

HymnCommands::HymnCommands(PresentationHub *hub, const LibraryStore *store)
    : m_hub(hub)
    , m_store(store)
{
    Q_ASSERT(hub && store);
}

bool HymnCommands::run(const QString &actionId, InputId input, const QVariantMap &params)
{
    if (actionId == Actions::Stanza)
        return goToStanza(input, param(params, Actions::ValueParam));
    if (actionId == Actions::Open)
        return open(input, params);
    if (actionId == Actions::QueueAdd)
        return enqueue(input, params);
    return false;
}

bool HymnCommands::handles(const QString &actionId)
{
    return actionId == Actions::Stanza || actionId == Actions::Open || actionId == Actions::QueueAdd;
}

// "2" = a 2ª estrofe; "chorus" = o primeiro refrão. Na apresentação do input pedido (ou na
// principal), mostrando a letra, como um clique na lista de estrofes da aba.
bool HymnCommands::goToStanza(InputId input, const QString &value)
{
    const InputId target = targetOf(input);
    const int hymnId = m_hub->inputView(target).value(QStringLiteral("hymn")).toMap().value(QStringLiteral("id")).toInt();
    const std::optional<Hymn> hymn = hymnId > 0 ? m_store->hymn(hymnId) : std::nullopt;
    if (!hymn)
        return false;
    bool isNumber = false;
    const int stanza = value.toInt(&isNumber);
    const int verse = value.compare(Actions::ChorusValue, Qt::CaseInsensitive) == 0
        ? StanzaPosition::verseOfChorus(*hymn)
        : (isNumber ? StanzaPosition::verseOfStanza(*hymn, stanza) : -1);
    if (verse < 0)
        return false;
    m_hub->jump(target, verse, 0);
    return true;
}

bool HymnCommands::open(InputId input, const QVariantMap &params)
{
    const int hymnId = findHymn(param(params, Actions::NumberParam), param(params, Actions::HymnalParam));
    const InputId target = targetOf(input);
    if (hymnId <= 0 || target == NoInput)
        return false;
    m_hub->presentHymnIn(m_hub->presentationOf(target), hymnId);
    return true;
}

// Já na fila: nada muda, e conta como feito (o operador pediu o que já é verdade).
bool HymnCommands::enqueue(InputId input, const QVariantMap &params)
{
    const int hymnId = findHymn(param(params, Actions::NumberParam), param(params, Actions::HymnalParam));
    const InputId target = targetOf(input);
    if (hymnId <= 0 || target == NoInput)
        return false;
    m_hub->enqueueIn(m_hub->presentationOf(target), hymnId);
    return true;
}

// NoInput se o input não é Hinário ou se o preset não tem nenhum.
InputId HymnCommands::targetOf(InputId input) const
{
    return input != NoInput ? m_hub->targetOf(input) : m_hub->mainInput();
}

int HymnCommands::findHymn(const QString &number, const QString &hymnal) const
{
    bool ok = false;
    const int wanted = number.toInt(&ok);
    if (!ok || wanted <= 0)
        return 0;
    QList<Hymn> found = m_store->allHymns(); // na ordem do repertório; "015" vale 15
    found.removeIf([wanted](const Hymn &hymn) { return hymn.number != wanted; });
    if (!hymnal.isEmpty()) {
        const QList<int> ids = hymnalIdsMatching(hymnal);
        found.removeIf([&](const Hymn &hymn) {
            return !ids.contains(hymn.hymnalId) && hymn.hymnalName.compare(hymnal, Qt::CaseInsensitive) != 0;
        });
    }
    const QString currentHymnal = m_hub->current().value(QStringLiteral("hymnalName")).toString();
    const auto sameHymnal = std::find_if(found.cbegin(), found.cend(),
                                         [&](const Hymn &hymn) { return hymn.hymnalName == currentHymnal; });
    if (hymnal.isEmpty() && sameHymnal != found.cend())
        return sameHymnal->id;
    return found.isEmpty() ? 0 : found.constFirst().id;
}

QList<int> HymnCommands::hymnalIdsMatching(const QString &hymnal) const
{
    bool isId = false;
    const int id = hymnal.toInt(&isId);
    if (isId)
        return {id};
    QList<int> ids;
    for (const Hymnal &each : m_store->hymnals()) {
        if (each.name.compare(hymnal, Qt::CaseInsensitive) == 0 || each.title.compare(hymnal, Qt::CaseInsensitive) == 0)
            ids.append(each.id);
    }
    return ids;
}

} // namespace take::meuhinario
