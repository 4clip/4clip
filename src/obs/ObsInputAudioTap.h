#pragma once

#include "AudioMixOutputs.h"

#include <obs.hpp>

namespace fourclip {

class AudioRing;

// "Solo nos fones": captura o som de uma fonte de input num AudioRing, pelo audio capture callback
// (obs_source_add_audio_capture_callback). A libobs entrega o som já filtrado (aba Áudio: gate,
// equalizador, compressor) e no formato do motor (float planar estéreo), mas antes do volume, do
// mudo e do atraso; aqui entra o ganho da aba (o volume da fonte) e o mudo é ignorado
// (pré-fader, como o PFL de uma mesa). O callback roda na thread de áudio da fonte: sem trava e
// sem alocar. Segura uma referência à fonte: solte antes de ela ser refeita.
class ObsInputAudioTap final : public AudioTap
{
public:
    ObsInputAudioTap(obs_source_t *source, AudioRing &ring);
    // Ao voltar de obs_source_remove_audio_capture_callback a libobs não chama mais receive.
    ~ObsInputAudioTap() override;
    ObsInputAudioTap(const ObsInputAudioTap &) = delete;
    ObsInputAudioTap &operator=(const ObsInputAudioTap &) = delete;

private:
    static void receive(void *param, obs_source_t *source, const audio_data *data, bool muted);
    void write(const float *left, const float *right, int frames, float gain);

    OBSSource m_source;
    AudioRing &m_ring;
};

} // namespace fourclip
