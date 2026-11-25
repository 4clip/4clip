#pragma once

#include "AudioMixOutputs.h"

#include <cstddef>

#include <obs.h>

namespace fourclip {

class AudioRing;

// Captura uma mixagem de um audio_t num AudioRing (audio_output_connect, como o raw audio
// callback da libobs): PCM float planar estéreo, já convertido pela libobs para a taxa pedida.
// `source` é o audio_t do Master do 4clip (ObsMasterBus, mixagem 0, depois do limiter) ou nullptr
// para o da libobs (0 = Master sem limiter, 1–5 = buses A–E). O callback roda na thread de áudio da libobs: só copia para o anel (sem
// trava, sem alocar; se o anel estiver cheio, descarta).
class ObsAudioTap final : public AudioTap
{
public:
    ObsAudioTap(audio_t *source, int mix, AudioRing &ring, int sampleRate);
    // Ao voltar de audio_output_disconnect a libobs não chama mais receive.
    ~ObsAudioTap() override;
    ObsAudioTap(const ObsAudioTap &) = delete;
    ObsAudioTap &operator=(const ObsAudioTap &) = delete;

private:
    static void receive(void *param, std::size_t mix, audio_data *data);

    audio_t *m_source;
    std::size_t m_mix;
    AudioRing &m_ring;
};

} // namespace fourclip
