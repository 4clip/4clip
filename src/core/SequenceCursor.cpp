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
    if (m_order.isEmpty() || delta == 0)
        return false;

    const int target = m_position + delta;
    if (target >= 0 && target < count()) {
        m_position = target;
        return true;
    }
    if (!m_loop)
        return false;
    m_position = ((target % count()) + count()) % count();
    return true;
}

} // namespace fourclip
