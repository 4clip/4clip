#include "RundownOverlayCues.h"

#include "Logging.h"
#include "OverlayController.h"

namespace fourclip {

RundownOverlayCues::RundownOverlayCues(OverlayController *overlays)
    : m_overlays(overlays)
{
}

void RundownOverlayCues::follow(const RundownItem *item)
{
    const RundownItemId id = item ? item->id : NoRundownItem;
    if (id == m_item || !m_overlays)
        return;
    const RundownOverlays next = item ? item->overlays : NoRundownOverlays;
    leave(next);
    enter(next);
    m_item = id;
    m_applied = next;
}

void RundownOverlayCues::adopt(const RundownItem *item)
{
    m_item = item ? item->id : NoRundownItem;
    m_applied = item ? item->overlays : NoRundownOverlays;
}

// O operador pode ter trocado o canal no meio: só desliga se ainda é o overlay do item.
void RundownOverlayCues::leave(const RundownOverlays &next)
{
    const auto &channels = m_overlays->channels();
    for (int channel = 0; channel < RundownOverlayChannels; ++channel) {
        const InputId mine = m_applied.at(channel);
        if (mine != NoInput && channels.at(channel) == mine && next.at(channel) != mine)
            m_overlays->clear(channel);
    }
}

void RundownOverlayCues::enter(const RundownOverlays &overlays)
{
    for (int channel = 0; channel < RundownOverlayChannels; ++channel) {
        if (overlays.at(channel) == NoInput)
            continue;
        qCDebug(lcSwitcher) << "Programação: overlay" << channel + 1 << "com o input" << overlays.at(channel);
        m_overlays->show(channel, overlays.at(channel));
    }
}

} // namespace fourclip
