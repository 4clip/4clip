#pragma once

#include "AudioMixes.h"
#include "InputKind.h"

#include <QVariantMap>

namespace fourclip {

// Aba Áudio das propriedades: vale para as fontes do input que têm som
// (câmera com áudio, vídeo, lista). Inputs sem som ignoram.
struct InputAudio
{
    // Quando o som do input sai no Master.
    enum class Mode {
        FollowVideo, // só no program ou num overlay ligado (o som de hoje)
        AlwaysOn,    // sempre que tocar, mesmo fora do ar (vídeos, listas, músicas, áudio solto)
    };

    // O modo com que cada tipo nasce (e o de preset sem a chave): vídeo e lista tocam pelo ▶ fora
    // do ar, como no vMix; câmeras, NDI e o resto seguem o vídeo.
    static Mode defaultModeFor(InputKind::Value kind);

    // Faixa de cada banda do equalizador, a mesma do basic_eq_filter da libobs.
    static constexpr double MinEqDb = -20.0;
    static constexpr double MaxEqDb = 20.0;

    double gainDb = 0.0; // -24 a +24: ajuste de origem (Propriedades)
    int delayMs = 0;     // 0 a 500, atraso para sincronizar com o vídeo
    bool noiseGate = false;
    bool compressor = false;
    // Equalizador de 3 bandas (o mockup pede 10, mas a libobs só tem o de 3; ver ARCHITECTURE).
    bool equalizer = false;
    double eqLowDb = 0.0;  // graves
    double eqMidDb = 0.0;  // médios
    double eqHighDb = 0.0; // agudos
    // Por último (inicializadores posicionais antigos continuam valendo): volume da faixa do
    // input no mixer (AudioVolume::MinDb a MaxDb), somado ao ganho, e quando o som sai.
    double volumeDb = 0.0;
    Mode mode = Mode::FollowVideo;

    bool operator==(const InputAudio &) const = default;

    // Chaves: gainDb, volumeDb, audioMode ("followVideo" | "alwaysOn"), delayMs, noiseGate,
    // compressor, equalizer, eqLowDb, eqMidDb, eqHighDb. Sem as do equalizador (preset antigo):
    // desligado e plano; sem volumeDb: 0 dB; sem audioMode: `missingMode` (o padrão do tipo, que
    // quem lê o input conhece). Valores fora da faixa são limitados.
    QVariantMap toMap() const;
    static InputAudio fromMap(const QVariantMap &map, Mode missingMode = Mode::FollowVideo);
};

} // namespace fourclip
