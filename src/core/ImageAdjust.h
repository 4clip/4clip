#pragma once

#include <QColor>
#include <QVariantMap>

namespace fourclip {

// Chroma key: remove uma cor de fundo (verde, azul) do input.
struct ChromaKey
{
    bool enabled = false;
    QColor color = QColor(0x1F, 0xA3, 0x4A);
    int tolerance = 32;  // %, 0–100
    int smoothness = 8;  // %, 0–50 (suavização da borda)

    bool operator==(const ChromaKey &) const = default;
};

// Aba Imagem das propriedades: correção de cor e chroma key. Valores neutros por padrão.
struct ImageAdjust
{
    double brightness = 0.0; // -1 a 1
    double contrast = 1.0;   // 0 a 2
    double saturation = 1.0; // 0 a 2
    double hue = 0.0;        // graus, -180 a 180
    double gamma = 1.0;      // 0.2 a 3
    ChromaKey chroma;

    bool isNeutralColor() const;
    bool operator==(const ImageAdjust &) const = default;

    // Chaves: brightness, contrast, saturation, hue, gamma, chroma {enabled, color "#RRGGBB",
    // tolerance, smoothness}. Chave ausente fica com o valor padrão.
    QVariantMap toMap() const;
    static ImageAdjust fromMap(const QVariantMap &map);
};

} // namespace fourclip
