#pragma once

#include "AudioMixOutputs.h"

#include <cstddef>

struct audio_data;

namespace take {

class AudioRing;

// Captura uma mixagem da libobs (0 = Master, 1–5 = buses A–E) num AudioRing, pelo raw audio
// callback (obs_add_raw_audio_callback): PCM float planar estéreo, já convertido pela libobs
// para a taxa pedida. O callback roda na thread de áudio da libobs: só copia para o anel (sem
// trava, sem alocar; se o anel estiver cheio, descarta).
class ObsAudioTap final : public AudioTap
{
public:
    ObsAudioTap(int mix, AudioRing &ring, int sampleRate);
    // Ao voltar de obs_remove_raw_audio_callback a libobs não chama mais receive.
    ~ObsAudioTap() override;
    ObsAudioTap(const ObsAudioTap &) = delete;
    ObsAudioTap &operator=(const ObsAudioTap &) = delete;

private:
    static void receive(void *param, std::size_t mix, audio_data *data);

    std::size_t m_mix;
    AudioRing &m_ring;
};

} // namespace take
