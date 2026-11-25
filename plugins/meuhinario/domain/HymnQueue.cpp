#include "HymnQueue.h"

namespace fourclip::meuhinario {

HymnQueue::HymnQueue(const QList<int> &ids)
{
    for (int id : ids)
        enqueue(id);
}

int HymnQueue::idAt(int index) const
{
    return isValidIndex(index) ? m_ids.at(index) : 0;
}

bool HymnQueue::enqueue(int hymnId)
{
    if (hymnId <= 0 || m_ids.contains(hymnId))
        return false;
    m_ids.append(hymnId);
    return true;
}

bool HymnQueue::remove(int index)
{
    if (!isValidIndex(index))
        return false;
    m_ids.removeAt(index);
    return true;
}

bool HymnQueue::move(int from, int to)
{
    if (!isValidIndex(from) || !isValidIndex(to) || from == to)
        return false;
    m_ids.move(from, to);
    return true;
}

int HymnQueue::neighbour(int hymnId, int delta) const
{
    const int index = m_ids.indexOf(hymnId);
    if (index < 0)
        return 0;
    return idAt(index + delta);
}

} // namespace fourclip::meuhinario
