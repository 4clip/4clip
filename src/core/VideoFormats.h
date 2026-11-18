#pragma once

#include "Project.h"

#include <QList>

namespace take {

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
// Igualdade com tolerância de FPS (29,97 vindo de JSON).
bool same(const VideoFormat &a, const VideoFormat &b);

} // namespace VideoFormats

} // namespace take
