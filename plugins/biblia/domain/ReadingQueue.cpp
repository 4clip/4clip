#include "ReadingQueue.h"

namespace fourclip::biblia {

Passage ReadingQueue::at(int index) const
{
    return isValidIndex(index) ? m_items.at(index) : Passage();
}

int ReadingQueue::add(const Passage &passage)
{
    if (!passage.isValid())
        return -1;
    const int existing = indexOf(passage);
    if (existing >= 0)
        return existing;
    m_items.append(passage);
    return int(m_items.size()) - 1;
}

bool ReadingQueue::remove(int index, int current)
{
    if (!isValidIndex(index) || index == current)
        return false;
    m_items.removeAt(index);
    return true;
}

bool ReadingQueue::move(int from, int to)
{
    if (!isValidIndex(from) || !isValidIndex(to) || from == to)
        return false;
    m_items.move(from, to);
    return true;
}

} // namespace fourclip::biblia
