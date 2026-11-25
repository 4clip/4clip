#pragma once

#include <QByteArray>
#include <QString>

// Reconhece imagens de fundo pelos primeiros bytes, sem decodificar (sem QtGui): o servidor só
// serve PNG, JPEG e WebP, e um corpo diferente disso não vai para o cache.
namespace fourclip::meuhinario::ImageFormat {

// "png", "jpg", "webp" ou vazio se não for nenhum deles.
QString extensionOf(const QByteArray &bytes);
bool isKnownExtension(const QString &extension);

} // namespace fourclip::meuhinario::ImageFormat
