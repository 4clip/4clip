#pragma once

#include "LoudnessMeter.h"

#include <cstddef>
#include <functional>

#include <obs.h>

namespace fourclip {

// Mede o loudness (EBU R128) da mixagem do program, a partir do áudio cru: o do Master do 4clip
// (ObsMasterBus, depois do limiter: o que sai de fato) ou, sem ele, a mixagem 0 da libobs.
class ObsLoudness
{
public:
    // Atenção: chamado na thread de áudio da libobs (LUFS momentânea e curta).
    using Callback = std::function<void(double momentaryLufs, double shortTermLufs)>;

    // `source`: o audio_t medido (o Master do 4clip; nulo: o Master cru da libobs).
    ObsLoudness(Callback onLoudness, audio_t *source);
    ~ObsLoudness();
    ObsLoudness(const ObsLoudness &) = delete;
    ObsLoudness &operator=(const ObsLoudness &) = delete;

private:
    static void receiveAudio(void *param, std::size_t mix, audio_data *data);
    void measure(const audio_data &data);

    Callback m_onLoudness;
    audio_t *m_source;
    LoudnessMeter m_meter; // só a thread de áudio mexe nele depois do construtor
    std::size_t m_reportedBlocks = 0;
};

} // namespace fourclip
