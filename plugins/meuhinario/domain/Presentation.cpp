#include "Presentation.h"

#include <QVariantList>

#include <algorithm>

namespace fourclip::meuhinario {

namespace {

const QString HymnIdKey = QStringLiteral("hymnId");
const QString VerseKey = QStringLiteral("verse");
const QString OffsetKey = QStringLiteral("offset");
const QString VisibleKey = QStringLiteral("visible");
const QString QueueKey = QStringLiteral("queue");

bool startsAfter(const Slide &slide, int verse, int offset)
{
    return slide.verse > verse || (slide.verse == verse && slide.offset > offset);
}

// Última tela que começa antes ou na posição (verse, offset): a que contém aquela linha.
int indexAt(const QList<Slide> &slides, int verse, int offset)
{
    if (slides.isEmpty())
        return -1;
    const auto after = std::find_if(slides.cbegin(), slides.cend(),
                                    [&](const Slide &slide) { return startsAfter(slide, verse, offset); });
    return std::max(0, int(after - slides.cbegin()) - 1);
}

QVariantList toVariantList(const QList<int> &ids)
{
    QVariantList list;
    for (int id : ids)
        list.append(id);
    return list;
}

QList<int> toIdList(const QVariantList &list)
{
    QList<int> ids;
    for (const QVariant &value : list)
        ids.append(value.toInt());
    return ids;
}

} // namespace

void Presentation::setHymn(const Hymn &hymn)
{
    m_hymn = hymn;
    first();
}

int Presentation::startHymnAt(const Hymn &hymn, int verse)
{
    startHymn(hymn);
    const QList<Slide> all = Slides::create(hymn.lyric, Slides::MaxLinesPerSlide);
    const bool exists = std::any_of(all.cbegin(), all.cend(),
                                    [verse](const Slide &slide) { return slide.verse == verse && !slide.end; });
    if (verse > 0 && exists)
        jumpTo(verse, 0);
    return m_verse;
}

void Presentation::updateHymn(const Hymn &hymn)
{
    if (hymn.id != m_hymn.id) {
        setHymn(hymn);
        return;
    }
    m_hymn = hymn;
}

QList<Slide> Presentation::slides(int linesPerSlide) const
{
    return Slides::create(m_hymn.lyric, linesPerSlide);
}

int Presentation::slideCount(int linesPerSlide) const
{
    return int(slides(linesPerSlide).size());
}

int Presentation::slideIndex(int linesPerSlide) const
{
    return indexAt(slides(linesPerSlide), m_verse, m_offset);
}

Slide Presentation::currentSlide(int linesPerSlide) const
{
    const QList<Slide> all = slides(linesPerSlide);
    const int index = indexAt(all, m_verse, m_offset);
    return index >= 0 ? all.at(index) : Slide { QString(), false, true, 0, 0 };
}

bool Presentation::atFinalScreen() const
{
    const QList<Slide> all = slides(Slides::MinLinesPerSlide);
    return !all.isEmpty() && indexAt(all, m_verse, m_offset) == all.size() - 1;
}

bool Presentation::step(int delta, int linesPerSlide)
{
    const QList<Slide> all = slides(linesPerSlide);
    const int target = indexAt(all, m_verse, m_offset) + delta;
    if (all.isEmpty() || target < 0 || target >= all.size())
        return false;
    moveTo(all.at(target));
    return true;
}

bool Presentation::canStep(int delta, int linesPerSlide) const
{
    if (m_hymn.id <= 0)
        return false;
    if (!m_visible)
        return true;
    const int target = slideIndex(linesPerSlide) + delta;
    return target >= 0 && target < slideCount(linesPerSlide);
}

void Presentation::jumpTo(int verse, int offset)
{
    m_verse = std::max(0, verse);
    m_offset = std::max(0, offset);
}

bool Presentation::remove(int index)
{
    if (m_queue.idAt(index) == m_hymn.id && m_hymn.id != 0)
        return false;
    return m_queue.remove(index);
}

QVariantMap Presentation::toMap() const
{
    return {
        { HymnIdKey, m_hymn.id },
        { VerseKey, m_verse },
        { OffsetKey, m_offset },
        { VisibleKey, m_visible },
        { QueueKey, toVariantList(queue()) },
    };
}

Presentation Presentation::fromMap(const QVariantMap &map)
{
    Presentation presentation;
    presentation.m_hymn.id = map.value(HymnIdKey).toInt();
    presentation.jumpTo(map.value(VerseKey).toInt(), map.value(OffsetKey).toInt());
    presentation.m_visible = map.value(VisibleKey).toBool();
    presentation.setQueue(toIdList(map.value(QueueKey).toList()));
    return presentation;
}

void Presentation::moveTo(const Slide &slide)
{
    m_verse = slide.verse;
    m_offset = slide.offset;
}

} // namespace fourclip::meuhinario
