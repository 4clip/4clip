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

} // namespace

QSize forKey(int key, QSize canvas)
{
    const QSize frame = canvas.isEmpty() ? Fallback : canvas;
    const int side = isMonitor(key) ? MonitorSide : CardSide;
    if (frame.width() >= frame.height())
        return {side, even(side * frame.height() / frame.width())};
    return {even(side * frame.width() / frame.height()), side};
}

} // namespace fourclip::ThumbnailSizes
