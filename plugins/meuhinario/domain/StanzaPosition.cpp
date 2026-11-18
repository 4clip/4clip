#include "StanzaPosition.h"

#include "Slides.h"

namespace take::meuhinario {

StanzaPosition StanzaPosition::of(const Hymn &hymn, int verse)
{
    StanzaPosition position;
    position.end = true;
    int lastVerse = -1;
    for (const Slide &slide : Slides::create(hymn.lyric, Slides::MaxLinesPerSlide)) {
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

} // namespace take::meuhinario
