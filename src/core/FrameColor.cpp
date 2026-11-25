#include "FrameColor.h"

#include <algorithm>

namespace fourclip {
namespace FrameColor {

QColor sample(const QImage &frame, QPointF point, int radius)
{
    if (frame.isNull() || point.x() < 0.0 || point.y() < 0.0 || point.x() > 1.0 || point.y() > 1.0)
        return {};
    const int centerX = std::min(frame.width() - 1, int(point.x() * frame.width()));
    const int centerY = std::min(frame.height() - 1, int(point.y() * frame.height()));
    const QImage pixels = frame.convertToFormat(QImage::Format_RGB32);
    long red = 0;
    long green = 0;
    long blue = 0;
    int count = 0;
    for (int y = std::max(0, centerY - radius); y <= std::min(frame.height() - 1, centerY + radius); ++y) {
        for (int x = std::max(0, centerX - radius); x <= std::min(frame.width() - 1, centerX + radius); ++x) {
            const QRgb pixel = pixels.pixel(x, y);
            red += qRed(pixel);
            green += qGreen(pixel);
            blue += qBlue(pixel);
            ++count;
        }
    }
    return QColor(int(red / count), int(green / count), int(blue / count));
}

QString hex(const QColor &color)
{
    return color.isValid() ? color.name(QColor::HexRgb).toUpper() : QString();
}

} // namespace FrameColor
} // namespace fourclip
