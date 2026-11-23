#include "ScoreboardPainter.h"

#include "BarPainter.h"
#include "FullScreenPainter.h"

namespace take::placar {

QImage ScoreboardPainter::render(const ScoreboardView &view, const ScoreboardLook &look, QSize size)
{
    if (look.layout == ScoreboardLook::Layout::FullScreen)
        return FullScreenPainter::render(view, size);
    return BarPainter::render(view, look.corner, size);
}

} // namespace take::placar
