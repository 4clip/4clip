#include "ReadingView.h"

#include "PanelLook.h"
#include "ReferenceFormat.h"
#include "ScreenText.h"

namespace fourclip::biblia {

ReadingView::ReadingView(PassageText text)
    : m_text(text)
{
}

QList<BibleScreen> ReadingView::screensFor(const DisplayStyle &style, const BibleReading &reading) const
{
    return BibleSlides::create(m_text.verses(reading.passage()), style.split, style.oneVerse);
}

ReadingFrame ReadingView::frameOf(const DisplayStyle &style, const BibleReading &reading) const
{
    ReadingFrame frame;
    frame.setting = PanelLook::settingFor(style);
    const QList<BibleScreen> screens = screensFor(style, reading);
    const int index = reading.screenIndex(screens);
    if (index < 0) {
        frame.options.hidden = true;
        return frame;
    }
    const Passage &passage = reading.passage();
    const ScreenText screen = ScreenText::of(screens.at(index), m_text.bookName(passage), passage.chapter,
        m_text.abbreviation(passage.version), style);
    frame.slide.text = screen.text;
    frame.options.reference = screen.reference;
    frame.options.hidden = !reading.visible();
    return frame;
}

QString ReadingView::screenReference(const BibleScreen &screen, const BibleReading &reading) const
{
    const Passage &passage = reading.passage();
    return ReferenceFormat::full(m_text.bookName(passage), passage.chapter, screen.firstVerse, screen.lastVerse);
}

} // namespace fourclip::biblia
