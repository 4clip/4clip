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

int ThumbnailRotation::intervalFor(const QList<int> &keys)
{
    return std::any_of(keys.cbegin(), keys.cend(), isFixed) ? MonitorIntervalMs : CardIntervalMs;
}

// No ritmo rápido, os cartões só entram a cada CyclesPerCard ciclos; no lento, todo ciclo.
bool ThumbnailRotation::cardsDue(bool fast)
{
    if (!fast)
        return true;
    if (m_cyclesSinceCards < CyclesPerCard) {
        ++m_cyclesSinceCards;
        return false;
    }
    m_cyclesSinceCards = 1;
    return true;
}

QList<int> ThumbnailRotation::next(const QList<int> &keys)
{
    QList<int> cards;
    for (int key : keys) {
        if (!isFixed(key))
            cards.append(key);
    }
    const bool fast = cards.size() < keys.size();
    const QList<int> chosen = cardsDue(fast) ? nextCards(cards) : QList<int>{};

    QList<int> result;
    for (int key : keys) {
        if (isFixed(key) || chosen.contains(key))
            result.append(key);
    }
    return result;
}

QList<int> ThumbnailRotation::nextCards(const QList<int> &cards)
{
    if (m_cursor >= cards.size())
        m_cursor = 0;
    QList<int> chosen;
    const qsizetype take = std::min<qsizetype>(m_cardsPerCycle, cards.size());
    for (qsizetype step = 0; step < take; ++step)
        chosen.append(cards.at((m_cursor + step) % cards.size()));
    if (!cards.isEmpty())
        m_cursor = (m_cursor + take) % cards.size();
    return chosen;
}

} // namespace fourclip
