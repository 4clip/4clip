#include "StanzaPosition.h"

#include "Slides.h"

namespace fourclip::meuhinario {

StanzaPosition StanzaPosition::of(const Hymn &hymn, int verse)
{
    StanzaPosition position;
    position.end = true;
    int lastVerse = -1;
    for (const Slide &slide : Slides::create(hymn.lyric, Slides::MaxLinesPerSlide)) {
        if (slide.verse == verse && !slide.end)
            position.lines += (position.lines.isEmpty() ? QString() : QStringLiteral("\n")) + slide.text;
        if (slide.verse == lastVerse)
            continue; // outra tela da mesma estrofe
        lastVerse = slide.verse;
        if (!slide.end && !slide.chorus)
            ++position.stanzas;
        if (slide.verse != verse)
            continue;
        position.end = slide.end;
        position.chorus = slide.chorus;
        position.stanza = slide.end ? 0 : position.stanzas;
        position.firstLine = slide.text.section(QLatin1Char('\n'), 0, 0);
    }
    return position;
}

int StanzaPosition::verseOfStanza(const Hymn &hymn, int stanza)
{
    int counted = 0;
    for (const Slide &slide : Slides::create(hymn.lyric, Slides::MaxLinesPerSlide)) {
        if (slide.end || slide.chorus || slide.offset != 0)
            continue; // só a primeira tela de cada estrofe
        if (++counted == stanza)
            return slide.verse;
    }
    return -1;
}

int StanzaPosition::verseOfChorus(const Hymn &hymn)
{
    for (const Slide &slide : Slides::create(hymn.lyric, Slides::MaxLinesPerSlide)) {
        if (slide.chorus)
            return slide.verse;
    }
    return -1;
}

} // namespace fourclip::meuhinario
