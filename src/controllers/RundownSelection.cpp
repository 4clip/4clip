#include "RundownSelection.h"

#include <algorithm>
#include <cstdlib>

namespace fourclip {

bool RundownSelection::click(RundownItemId id, Mode mode, const QList<RundownItemId> &order)
{
    if (!order.contains(id))
        return false;
    const QList<RundownItemId> before = m_ids;
    if (mode == Mode::Extend && order.contains(m_anchor)) {
        m_ids = range(id, order);
        return m_ids != before;
    }
    if (mode == Mode::Toggle && m_ids.contains(id))
        m_ids.removeAll(id);
    else if (mode == Mode::Toggle)
        m_ids.append(id);
    else
        m_ids = {id};
    m_anchor = id;
    return m_ids != before;
}

bool RundownSelection::clear()
{
    m_anchor = NoRundownItem;
    if (m_ids.isEmpty())
        return false;
    m_ids.clear();
    return true;
}

bool RundownSelection::keepOnly(const QList<RundownItemId> &order)
{
    if (!order.contains(m_anchor))
        m_anchor = NoRundownItem;
    return m_ids.removeIf([&order](RundownItemId id) { return !order.contains(id); }) > 0;
}

QList<RundownItemId> RundownSelection::range(RundownItemId to, const QList<RundownItemId> &order) const
{
    const int from = int(order.indexOf(m_anchor));
    const int until = int(order.indexOf(to));
    return order.mid(std::min(from, until), std::abs(until - from) + 1);
}

} // namespace fourclip
