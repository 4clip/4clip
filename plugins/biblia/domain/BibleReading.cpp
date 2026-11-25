#include "BibleReading.h"

#include <algorithm>

namespace fourclip::biblia {

namespace {

const QString PassageKey = QStringLiteral("passage");
const QString VerseKey = QStringLiteral("verse");
const QString PartKey = QStringLiteral("part");
const QString VisibleKey = QStringLiteral("visible");
const QString QueueKey = QStringLiteral("queue");

// (versículo, parte) da tela vem antes ou na posição.
bool startsAtOrBefore(const BibleScreen &screen, int verse, int part)
{
    return screen.firstVerse < verse || (screen.firstVerse == verse && screen.part <= part);
}

QVariantList queueToList(const ReadingQueue &queue)
{
    QVariantList list;
    for (const Passage &passage : queue.items())
        list.append(passage.toMap());
    return list;
}

} // namespace

bool BibleReading::open(const Passage &passage, bool show)
{
    if (!passage.isValid())
        return false;
    m_queue.add(passage);
    m_passage = passage;
    m_verse = passage.start;
    m_part = 0;
    m_visible = show;
    return true;
}

bool BibleReading::step(int delta, const QList<BibleScreen> &screens)
{
    const int index = screenIndex(screens);
    if (index < 0)
        return false;
    if (!m_visible && delta > 0) {
        m_visible = true;
        return true;
    }
    const int target = index + delta;
    if (target < 0 || target >= screens.size())
        return false;
    moveTo(screens.at(target));
    return true;
}

bool BibleReading::first(const QList<BibleScreen> &screens)
{
    if (screens.isEmpty())
        return false;
    moveTo(screens.first());
    return true;
}

bool BibleReading::jumpToVerse(int number)
{
    if (!m_passage.isValid() || number < m_passage.start || number > m_passage.end)
        return false;
    m_verse = number;
    m_part = 0;
    return true;
}

int BibleReading::screenIndex(const QList<BibleScreen> &screens) const
{
    if (screens.isEmpty())
        return -1;
    int found = 0;
    for (int i = 0; i < screens.size(); ++i) {
        if (startsAtOrBefore(screens.at(i), m_verse, m_part))
            found = i;
    }
    return found;
}

bool BibleReading::openQueued(int delta)
{
    const int target = m_queue.indexOf(m_passage) + delta;
    if (target < 0 || target >= m_queue.size() || target == m_queue.indexOf(m_passage))
        return false;
    return open(m_queue.at(target), m_visible);
}

QVariantMap BibleReading::toMap() const
{
    return {
        {PassageKey, m_passage.toMap()},
        {VerseKey, m_verse},
        {PartKey, m_part},
        {VisibleKey, m_visible},
        {QueueKey, queueToList(m_queue)},
    };
}

BibleReading BibleReading::fromMap(const QVariantMap &map)
{
    BibleReading reading;
    for (const QVariant &item : map.value(QueueKey).toList())
        reading.m_queue.add(Passage::fromMap(item.toMap()));
    const Passage passage = Passage::fromMap(map.value(PassageKey).toMap());
    if (!reading.open(passage, map.value(VisibleKey).toBool()))
        return reading;
    if (!reading.jumpToVerse(map.value(VerseKey).toInt()))
        return reading;
    reading.m_part = std::max(0, map.value(PartKey).toInt());
    return reading;
}

bool BibleReading::operator==(const BibleReading &other) const
{
    return m_passage == other.m_passage && m_verse == other.m_verse && m_part == other.m_part
        && m_visible == other.m_visible && m_queue.items() == other.m_queue.items();
}

void BibleReading::moveTo(const BibleScreen &screen)
{
    m_verse = screen.firstVerse;
    m_part = screen.part;
}

} // namespace fourclip::biblia
