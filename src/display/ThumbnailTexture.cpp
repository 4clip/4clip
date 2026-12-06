#include "ThumbnailTexture.h"

#include <rhi/qrhi.h>

namespace fourclip {

namespace {

// BGRA8 recebe o QImage como ele vem do motor (RGB32/ARGB32 são BGRA na memória); sem BGRA8 na
// placa, converte para RGBA8.
QImage uploadable(QRhi *rhi, const QImage &image, QRhiTexture::Format *format)
{
    const bool bgraLayout = image.format() == QImage::Format_RGB32
                            || image.format() == QImage::Format_ARGB32_Premultiplied;
    if (bgraLayout && rhi->isTextureFormatSupported(QRhiTexture::BGRA8)) {
        *format = QRhiTexture::BGRA8;
        return image;
    }
    *format = QRhiTexture::RGBA8;
    return image.convertToFormat(QImage::Format_RGBA8888_Premultiplied);
}

} // namespace

ThumbnailTexture::~ThumbnailTexture()
{
    if (m_texture)
        m_texture->deleteLater();
}

void ThumbnailTexture::setImage(const QImage &image)
{
    m_pending = image;
    m_size = image.size();
    m_hasAlpha = image.hasAlphaChannel();
}

qint64 ThumbnailTexture::comparisonKey() const
{
    // Textura nova (outro tamanho) é outra para o renderizador, mesmo que caia no endereço da
    // antiga: o id do QRhi nunca se repete.
    return m_texture ? qint64(m_texture->globalResourceId()) : qint64(quintptr(this));
}

void ThumbnailTexture::commitTextureOperations(QRhi *rhi, QRhiResourceUpdateBatch *resourceUpdates)
{
    if (m_pending.isNull() || !rhi || !resourceUpdates)
        return;
    QRhiTexture::Format format = QRhiTexture::RGBA8;
    const QImage image = uploadable(rhi, m_pending, &format);
    m_pending = {};
    if (!m_texture || m_texture->pixelSize() != image.size() || m_texture->format() != format) {
        if (m_texture)
            m_texture->deleteLater(); // o quadro em voo ainda pode usá-la
        m_texture = rhi->newTexture(format, image.size());
        if (!m_texture->create()) {
            delete m_texture;
            m_texture = nullptr;
            return;
        }
    }
    resourceUpdates->uploadTexture(m_texture, image);
}

} // namespace fourclip
