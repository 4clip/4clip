#pragma once

#include <QVariantMap>

namespace take {

// Aba Áudio das propriedades: vale para as fontes do input que têm som
// (câmera com áudio, vídeo, lista). Inputs sem som ignoram.
struct InputAudio
{
    double gainDb = 0.0; // -24 a +24
    int delayMs = 0;     // 0 a 500, atraso para sincronizar com o vídeo
    bool noiseGate = false;
    bool compressor = false;

    bool operator==(const InputAudio &) const = default;

    // Chaves: gainDb, delayMs, noiseGate, compressor.
    QVariantMap toMap() const;
    static InputAudio fromMap(const QVariantMap &map);
};

} // namespace take
