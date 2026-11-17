#pragma once

#include <QVariantMap>

namespace take {

// Recorte em pixels do quadro do input, antes de zoom e posição.
struct Crop
{
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;

    bool operator==(const Crop &) const = default;
};

// Onde e em que tamanho uma imagem fica no quadro (aba Posição, e cada camada).
//   zoom      1 = quadro inteiro; 0.5 = metade do tamanho.
//   panX/Y    deslocamento do centro em metades do quadro: panX 1 leva o centro à borda
//             direita, panY 1 à borda de cima (positivo para cima, como no mockup).
//   rotation  graus, sentido horário.
struct Placement
{
    double zoom = 1.0;
    double panX = 0.0;
    double panY = 0.0;
    double rotation = 0.0;
    Crop crop;

    bool isIdentity() const { return *this == Placement(); }
    bool operator==(const Placement &) const = default;

    // Chaves: zoom, panX, panY, rotation, crop {left, top, right, bottom}.
    QVariantMap toMap() const;
    static Placement fromMap(const QVariantMap &map);
};

} // namespace take
