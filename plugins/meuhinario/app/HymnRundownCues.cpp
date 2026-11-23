#include "HymnRundownCues.h"

#include "Actions.h"
#include "LibraryStore.h"
#include "PresentationHub.h"

#include <QCoreApplication>

namespace take::meuhinario {

namespace {

QString labelOf(const Hymn &hymn)
{
    return QCoreApplication::translate("take::meuhinario::HymnRundownCues", "Hino %1 · %2")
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
    const QString presentation = m_hub->presentationOf(input);
    if (!presentation.isEmpty()) {
        for (const int hymnId : m_hub->presentation(presentation).queue()) {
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
    if (m_hub->presentation(presentation).hymn().id != hymnId)
        m_hub->presentHymnIn(presentation, hymnId);
    return true;
}

InputId HymnRundownCues::inputOf(const QVariantMap &params)
{
    return params.value(Actions::InputParam, NoInput).toInt();
}

} // namespace take::meuhinario
