#include "BlackAsAlpha.h"

#include <QDir>
#include <QFileInfo>
#include <QSaveFile>

#include <algorithm>

namespace fourclip::plugincommon::BlackAsAlpha {

namespace {

QRgb lightAsAlpha(QRgb premultiplied)
{
    const int red = qRed(premultiplied);
    const int green = qGreen(premultiplied);
    const int blue = qBlue(premultiplied);
    return qRgba(red, green, blue, std::max({red, green, blue}));
}

bool isFresh(const QFileInfo &converted, const QFileInfo &source)
{
    return converted.exists() && converted.lastModified() >= source.lastModified();
}

} // namespace

// Premultiplicado, os canais já são a cor sobre preto; com alfa = o maior deles, continuam
// válidos (nenhum canal passa do alfa).
QImage convert(const QImage &image)
{
    QImage result = image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    for (int y = 0; y < result.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(result.scanLine(y));
        std::transform(line, line + result.width(), line, lightAsAlpha);
    }
    return result;
}

QString fileFor(const QString &source, const QString &cacheDir)
{
    const QFileInfo origin(source);
    if (source.isEmpty() || !origin.exists() || !QDir().mkpath(cacheDir))
        return {};
    const QString target = QDir(cacheDir).filePath(origin.completeBaseName() + QStringLiteral("-sem-preto.png"));
    if (isFresh(QFileInfo(target), origin))
        return target;
    // Arquivo inteiro de uma vez (QSaveFile): o quadro desenhado em segundo plano e a página web
    // podem pedir a mesma imagem ao mesmo tempo, e nenhum pode ler um PNG pela metade.
    const QImage image(source);
    QSaveFile file(target);
    if (image.isNull() || !file.open(QIODevice::WriteOnly) || !convert(image).save(&file, "PNG") || !file.commit())
        return {};
    return target;
}

} // namespace fourclip::plugincommon::BlackAsAlpha
