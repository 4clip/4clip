#pragma once

#include <cstddef>

#include <obs.h>

namespace fourclip {

class NdiSendWorker;

// Liga o Master do 4clip (o audio_t do ObsMasterBus, mixagem 0, depois do limiter) ao
// NdiSendWorker de uma saída NDI, como o ObsAudioTap: PCM float planar estéreo na taxa do motor.
// Entrega com o timestamp da libobs (o mesmo relógio do vídeo), que o anel do ObsAudioTap
// perderia. `master` nullptr: o áudio da libobs (Master sem limiter). O callback roda na thread
// de áudio da libobs: só entrega ao worker.
class ObsNdiAudioFeed
{
public:
    ObsNdiAudioFeed(audio_t *master, int sampleRate, NdiSendWorker &worker);
    // Ao voltar de audio_output_disconnect a libobs não chama mais receive.
    ~ObsNdiAudioFeed();
    ObsNdiAudioFeed(const ObsNdiAudioFeed &) = delete;
    ObsNdiAudioFeed &operator=(const ObsNdiAudioFeed &) = delete;

    bool connected() const { return m_connected; }

private:
    static void receive(void *param, std::size_t mix, audio_data *data);

    audio_t *m_audio;
    NdiSendWorker &m_worker;
    bool m_connected = false;
};

} // namespace fourclip
