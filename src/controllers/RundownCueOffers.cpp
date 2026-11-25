#include "RundownCueOffers.h"

#include "InputModel.h"
#include "Logging.h"
#include "RundownCues.h"
#include "RundownEditor.h"

#include <algorithm>

namespace fourclip {

RundownCueOffers::RundownCueOffers(Rundown &rundown, const InputModel *inputs)
    : m_rundown(rundown)
    , m_inputs(inputs)
{
}

QVariantList RundownCueOffers::offers(InputId input) const
{
    QVariantList list;
    for (const RundownCue &offer : offersFor(input))
        list.append(QVariantMap{{QStringLiteral("key"), offer.key}, {QStringLiteral("label"), offer.label}});
    return list;
}

bool RundownCueOffers::add(InputId input, const QString &key)
{
    const QList<RundownCue> offers = offersFor(input);
    const auto found = std::find_if(offers.cbegin(), offers.cend(), [&key](const RundownCue &c) { return c.key == key; });
    if (found == offers.cend()) {
        qCDebug(lcSwitcher) << "Programação: oferta" << key << "não existe mais no input" << input;
        return false;
    }
    RundownEditor(m_rundown).add(input, *found);
    return true;
}

bool RundownCueOffers::addAll(InputId input)
{
    const QList<RundownCue> offers = offersFor(input);
    RundownEditor editor(m_rundown);
    for (const RundownCue &offer : offers)
        editor.add(input, offer);
    return !offers.isEmpty();
}

QList<RundownCue> RundownCueOffers::offersFor(InputId input) const
{
    if (!m_cues || !m_inputs->contains(input))
        return {};
    return m_cues->offers(input);
}

} // namespace fourclip
