#include "ThumbnailSizes.h"

#include "Engine.h"

#include <algorithm>

namespace fourclip::ThumbnailSizes {

namespace {

constexpr QSize Fallback{16, 9};

bool isMonitor(int key)
{
    return key == ProgramThumbnailKey || key == PreviewThumbnailKey;
}

// Lado proporcional, par (a textura e a cópia para a CPU não ganham meia linha) e nunca zero.
int even(int length)
{
    return std::max(2, length - length % 2);
}

// O lado da chave para a densidade da tela, entre o mínimo e o da tela Retina (a prévia do
// rascunho tem lado fixo, DraftSide).
int sideFor(int key, double pixelRatio)
{
    if (key == DraftThumbnailKey)
        return DraftSide;
    const int full = isMonitor(key) ? MonitorSide : CardSide;
    const int minimum = isMonitor(key) ? MinMonitorSide : MinCardSide;
    const double ratio = std::clamp(pixelRatio, 1.0, ReferencePixelRatio) / ReferencePixelRatio;
    return std::max(minimum, static_cast<int>(full * ratio));
}

} // namespace

QSize forKey(int key, QSize canvas, double pixelRatio)
{
    const QSize frame = canvas.isEmpty() ? Fallback : canvas;
    const int side = sideFor(key, pixelRatio);
    if (frame.width() >= frame.height())
        return {side, even(side * frame.height() / frame.width())};
    return {even(side * frame.width() / frame.height()), side};
}

} // namespace fourclip::ThumbnailSizes
