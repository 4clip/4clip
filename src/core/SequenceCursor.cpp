#include "SequenceCursor.h"

#include <QRandomGenerator>

#include <algorithm>
#include <numeric>

namespace fourclip {

void SequenceCursor::reset(int count, bool loop, bool shuffle, unsigned int seed)
{
    m_order.resize(std::max(0, count));
    std::iota(m_order.begin(), m_order.end(), 0);
    if (shuffle && count > 1) {
        QRandomGenerator generator = seed ? QRandomGenerator(seed) : QRandomGenerator::securelySeeded();
        std::shuffle(m_order.begin(), m_order.end(), generator);
    }
    m_position = 0;
    m_loop = loop;
}

int SequenceCursor::currentItem() const
{
    return m_order.isEmpty() ? -1 : m_order.at(m_position);
}

bool SequenceCursor::step(int delta)
{
    if (delta == 0)
        return false;
    const int target = positionAfter(delta);
    if (target < 0)
        return false;
    m_position = target;
    return true;
}

int SequenceCursor::itemAt(int delta) const
{
    const int target = positionAfter(delta);
    return target < 0 ? -1 : m_order.at(target);
}

int SequenceCursor::positionAfter(int delta) const
{
    if (m_order.isEmpty())
        return -1;
    const int target = m_position + delta;
    if (target >= 0 && target < count())
        return target;
    if (!m_loop)
        return -1;
    return ((target % count()) + count()) % count();
}

} // namespace fourclip
