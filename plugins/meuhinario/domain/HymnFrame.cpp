#include "HymnFrame.h"

namespace airo::meuhinario {

HymnFrame HymnFrame::of(const Presentation &show, const PresentationSetting &setting)
{
    HymnFrame frame;
    frame.setting = setting;
    frame.slide = show.currentSlide(setting.linesPerSlide);
    frame.options.hidden = !show.showsLyrics(); // apresentação parada ou sem hino: só o fundo
    return frame;
}

} // namespace airo::meuhinario
