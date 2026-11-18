#pragma once

#include "LoudnessMeter.h"

#include <cstddef>
#include <functional>

struct audio_data;

namespace take {

// Mede o loudness (EBU R128) da mixagem do program, a partir do áudio cru da libobs.
class ObsLoudness
{
public:
    // Atenção: chamado na thread de áudio da libobs (LUFS momentânea e curta).
    using Callback = std::function<void(double momentaryLufs, double shortTermLufs)>;

    explicit ObsLoudness(Callback onLoudness);
    ~ObsLoudness();
    ObsLoudness(const ObsLoudness &) = delete;
    ObsLoudness &operator=(const ObsLoudness &) = delete;

private:
    static void receiveAudio(void *param, std::size_t mix, audio_data *data);
    void measure(const audio_data &data);

    Callback m_onLoudness;
    LoudnessMeter m_meter; // só a thread de áudio mexe nele depois do construtor
    std::size_t m_reportedBlocks = 0;
};

} // namespace take
