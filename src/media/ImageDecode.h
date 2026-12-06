#pragma once

#include <QImage>
#include <QSize>
#include <QString>

namespace fourclip {

// Imagem pronta para subir à GPU sem conversão na thread de vídeo: ARGB32 premultiplicado (BGRA na
// memória, como a libobs a quer) e, se for maior que `bounds`, encolhida para caber nele com a
// mesma proporção. `bounds` vazio: tamanho original. A foto do celular sai em pé (orientação do
// EXIF). Para ler fora da thread da interface e da de vídeo (StillFrame).
namespace ImageDecode {

// Nula se o arquivo não abre.
QImage read(const QString &file, const QSize &bounds);
// A mesma regra para uma imagem já em memória (o quadro desenhado por um plugin).
QImage prepared(const QImage &image, const QSize &bounds);

} // namespace ImageDecode
} // namespace fourclip
