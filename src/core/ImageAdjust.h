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

// Luma key: remove o que é escuro (fundo preto), pelo brilho e não pela cor. Serve onde o chroma
// key não serve: preto não tem matiz, e um chroma no preto levaria junto o cinza e o branco da
// letra. Fica o que é mais claro que `threshold`; a `smoothness` deixa semitransparente a faixa
// logo acima dele (borda e sombra suaves, em vez de serrilhadas).
struct LumaKey
{
    bool enabled = false;
    int threshold = 12;  // %, 0–100 (brilho abaixo do qual some)
    int smoothness = 8;  // %, 0–50

    bool operator==(const LumaKey &) const = default;
};

// Aba Imagem das propriedades: correção de cor, chroma key e luma key. Valores neutros por padrão.
struct ImageAdjust
{
    double brightness = 0.0; // -1 a 1
    double contrast = 1.0;   // 0 a 2
    double saturation = 1.0; // 0 a 2
    double hue = 0.0;        // graus, -180 a 180
    double gamma = 1.0;      // 0.2 a 3
    ChromaKey chroma;
    LumaKey luma;

    bool isNeutralColor() const;
    bool operator==(const ImageAdjust &) const = default;

    // Chaves: brightness, contrast, saturation, hue, gamma, chroma {enabled, color "#RRGGBB",
    // tolerance, smoothness}, luma {enabled, threshold, smoothness}. Chave ausente fica com o
    // valor padrão.
    QVariantMap toMap() const;
    static ImageAdjust fromMap(const QVariantMap &map);
};

} // namespace fourclip
