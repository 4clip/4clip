#include "ThumbnailRotation.h"

#include <algorithm>

namespace fourclip {

namespace {

bool isFixed(int key)
{
    return key < 0;
}

} // namespace

ThumbnailRotation::ThumbnailRotation(int cardsPerCycle)
    : m_cardsPerCycle(std::max(1, cardsPerCycle))
{
}

QList<int> ThumbnailRotation::next(const QList<int> &keys)
{
    QList<int> cards;
    for (int key : keys) {
        if (!isFixed(key))
            cards.append(key);
    }
    if (m_cursor >= cards.size())
        m_cursor = 0;
    QList<int> chosen;
    const qsizetype take = std::min<qsizetype>(m_cardsPerCycle, cards.size());
    for (qsizetype step = 0; step < take; ++step)
        chosen.append(cards.at((m_cursor + step) % cards.size()));
    if (!cards.isEmpty())
        m_cursor = (m_cursor + take) % cards.size();

    QList<int> result;
    for (int key : keys) {
        if (isFixed(key) || chosen.contains(key))
            result.append(key);
    }
    return result;
}

} // namespace fourclip
