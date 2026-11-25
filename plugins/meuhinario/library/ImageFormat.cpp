#include "ImageFormat.h"

namespace fourclip::meuhinario::ImageFormat {

namespace {
constexpr qsizetype RiffHeaderSize = 12;
constexpr qsizetype WebpTagOffset = 8;
} // namespace

QString extensionOf(const QByteArray &bytes)
{
    if (bytes.startsWith("\x89PNG\r\n\x1a\n"))
        return QStringLiteral("png");
    if (bytes.startsWith("\xff\xd8\xff"))
        return QStringLiteral("jpg");
    if (bytes.size() >= RiffHeaderSize && bytes.startsWith("RIFF") && bytes.mid(WebpTagOffset, 4) == "WEBP")
        return QStringLiteral("webp");
    return {};
}

bool isKnownExtension(const QString &extension)
{
    return extension == QLatin1String("png") || extension == QLatin1String("jpg")
        || extension == QLatin1String("webp");
}

} // namespace fourclip::meuhinario::ImageFormat
