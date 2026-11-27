#include "RundownAirTimer.h"

namespace fourclip {

RundownAirTimer::RundownAirTimer(QObject *parent)
    : QObject(parent)
{
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, [this] { emit expired(m_item); });
}

void RundownAirTimer::follow(const RundownItem *item)
{
    const RundownItemId id = item ? item->id : NoRundownItem;
    if (id == m_item)
        return;
    m_item = id;
    m_timer.stop();
    if (item && item->airLimitMs > 0)
        m_timer.start(item->airLimitMs);
}

void RundownAirTimer::adopt(const RundownItem *item)
{
    const RundownItemId id = item ? item->id : NoRundownItem;
    if (id == m_item)
        return;
    m_item = id;
    m_timer.stop();
}

} // namespace fourclip
