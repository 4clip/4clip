#include "HymnRundownCues.h"

#include "Actions.h"
#include "LibraryStore.h"
#include "PresentationHub.h"

#include <QCoreApplication>

namespace fourclip::meuhinario {

namespace {

QString labelOf(const Hymn &hymn)
{
    return QCoreApplication::translate("fourclip::meuhinario::HymnRundownCues", "Hino %1 · %2")
        .arg(hymn.number)
        .arg(hymn.name);
}

QVariantMap cueOf(const Hymn &hymn)
{
    return {
        {QStringLiteral("key"), QStringLiteral("hymn:%1").arg(hymn.id)},
        {QStringLiteral("label"), labelOf(hymn)},
        {QStringLiteral("action"), Actions::Cue},
        {QStringLiteral("params"), QVariantMap{{Actions::HymnParam, hymn.id}}},
    };
}

} // namespace

HymnRundownCues::HymnRundownCues(PresentationHub *hub, const LibraryStore *store)
    : m_hub(hub)
    , m_store(store)
{
    Q_ASSERT(hub && store);
}

QVariantMap HymnRundownCues::offers(InputId input) const
{
    QVariantList cues;
    const QString presentationId = m_hub->presentationOf(input);
    if (!presentationId.isEmpty()) {
        // Cópia local: queue() devolve referência para dentro da apresentação, que o hub devolve
        // por valor (no for direto ela morreria antes do laço).
        const Presentation presentation = m_hub->presentation(presentationId);
        for (const int hymnId : presentation.queue()) {
            if (const std::optional<Hymn> hymn = m_store->hymn(hymnId))
                cues.append(cueOf(*hymn));
        }
    }
    return {{QStringLiteral("cues"), cues}};
}

bool HymnRundownCues::run(InputId input, const QVariantMap &params)
{
    const QString presentation = m_hub->presentationOf(input);
    const int hymnId = params.value(Actions::HymnParam).toInt();
    if (presentation.isEmpty() || hymnId <= 0 || !m_store->hymn(hymnId))
        return false;
    if (!continues(m_hub->presentation(presentation), hymnId))
        m_hub->presentHymnIn(presentation, hymnId);
    return true;
}

// O mesmo hino visível no meio da letra segue onde está; oculto (■) ou na tela final, volta ao
// começo visível: o take nunca leva ao ar só o fundo.
bool HymnRundownCues::continues(const Presentation &show, int hymnId)
{
    return show.hymn().id == hymnId && show.visible() && !show.atFinalScreen();
}

InputId HymnRundownCues::inputOf(const QVariantMap &params)
{
    return params.value(Actions::InputParam, NoInput).toInt();
}

} // namespace fourclip::meuhinario
