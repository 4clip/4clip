#pragma once

#include "Project.h"

#include <QList>

namespace fourclip {

// Formatos de vídeo que o operador pode escolher para o preset (Configurações › Vídeo).
namespace VideoFormats {

struct Resolution
{
    int width;
    int height;
};

QList<Resolution> resolutions();
QList<double> frameRates();

bool isResolution(int width, int height);
bool isFrameRate(double fps);
// Igualdade com tolerância de FPS (29,97 vindo de JSON), cor incluída.
bool same(const VideoFormat &a, const VideoFormat &b);
// Mesmo quadro (resolução e FPS), sem olhar a cor: as fontes enquadradas no canvas só precisam
// ser refeitas quando o quadro muda.
bool sameFrame(const VideoFormat &a, const VideoFormat &b);

} // namespace VideoFormats

} // namespace fourclip
