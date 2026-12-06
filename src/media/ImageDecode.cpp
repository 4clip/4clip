#include "ImageDecode.h"

#include <QImageReader>

namespace fourclip {
namespace ImageDecode {

namespace {

constexpr QImage::Format GpuFormat = QImage::Format_ARGB32_Premultiplied;

bool fits(const QSize &size, const QSize &bounds)
{
    return bounds.isEmpty() || (size.width() <= bounds.width() && size.height() <= bounds.height());
}

} // namespace

QImage read(const QString &file, const QSize &bounds)
{
    QImageReader reader(file);
    reader.setAutoTransform(true);
    return prepared(reader.read(), bounds);
}

QImage prepared(const QImage &image, const QSize &bounds)
{
    if (image.isNull())
        return {};
    QImage result = fits(image.size(), bounds)
                        ? image
                        : image.scaled(bounds, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    if (result.format() != GpuFormat)
        result.convertTo(GpuFormat);
    return result;
}

} // namespace ImageDecode
} // namespace fourclip
