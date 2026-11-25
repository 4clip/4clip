#pragma once

#include <QVariantMap>

namespace fourclip {

// Aba Áudio das propriedades: vale para as fontes do input que têm som
// (câmera com áudio, vídeo, lista). Inputs sem som ignoram.
struct InputAudio
{
    // Faixa de cada banda do equalizador, a mesma do basic_eq_filter da libobs.
    static constexpr double MinEqDb = -20.0;
    static constexpr double MaxEqDb = 20.0;

    double gainDb = 0.0; // -24 a +24
    int delayMs = 0;     // 0 a 500, atraso para sincronizar com o vídeo
    bool noiseGate = false;
    bool compressor = false;
    // Equalizador de 3 bandas (o mockup pede 10, mas a libobs só tem o de 3; ver ARCHITECTURE).
    bool equalizer = false;
    double eqLowDb = 0.0;  // graves
    double eqMidDb = 0.0;  // médios
    double eqHighDb = 0.0; // agudos

    bool operator==(const InputAudio &) const = default;

    // Chaves: gainDb, delayMs, noiseGate, compressor, equalizer, eqLowDb, eqMidDb, eqHighDb.
    // Sem as do equalizador (preset antigo): desligado e plano. Bandas fora da faixa são limitadas.
    QVariantMap toMap() const;
    static InputAudio fromMap(const QVariantMap &map);
};

} // namespace fourclip
