#pragma once

#include "AudioRing.h"
#include "AudioTimeline.h"
#include "InputId.h"
#include "WavWriter.h"

#include <obs.hpp>

#include <vector>

namespace take {

// Um WAV do MultiCorder: o som de uma fonte de input, pelo audio capture callback
// (obs_source_add_audio_capture_callback). A libobs entrega o som depois dos filtros da aba
// Áudio, no formato do motor (float planar estéreo) e antes do volume e do mudo: o WAV é o
// material bruto do input, como a imagem ISO, e ignora o mudo.
//
// O callback roda na thread de áudio da fonte e só escreve num AudioRing (sem trava, sem
// alocar). drain(), na thread do Qt, passa o anel para o disco e completa com silêncio o tempo
// em que a fonte não tocou (AudioTimeline). Segura uma referência à fonte: solte (attach(nullptr))
// antes de ela ser refeita e ligue na nova depois.
class ObsAudioIsoFile
{
public:
    ObsAudioIsoFile(InputId input, int sampleRate, quint64 startNs);
    // Solta a fonte e fecha o arquivo (sem completar o silêncio: use finish).
    ~ObsAudioIsoFile();
    ObsAudioIsoFile(const ObsAudioIsoFile &) = delete;
    ObsAudioIsoFile &operator=(const ObsAudioIsoFile &) = delete;

    bool open(const QString &path);
    // Troca a fonte escutada; nullptr só solta (o arquivo segue, com silêncio).
    void attach(obs_source_t *source);
    // Grava o que chegou e o silêncio que falta até `nowNs`. false: o arquivo falhou (error()).
    bool drain(quint64 nowNs);
    // Solta a fonte, grava o resto e o silêncio até `nowNs` e fecha.
    bool finish(quint64 nowNs);

    InputId input() const { return m_input; }
    QString error() const { return m_writer.error(); }

private:
    static void receive(void *param, obs_source_t *source, const audio_data *data, bool muted);
    void detach();
    bool writeAvailable();

    const InputId m_input;
    const int m_sampleRate;
    OBSSource m_source;
    AudioRing m_ring;
    AudioTimeline m_timeline;
    WavWriter m_writer;
    std::vector<float> m_block; // quadros intercalados lidos do anel, antes do disco
    quint64 m_dropped = 0;      // o que o anel já descartou e o log já contou
    int m_drainsSinceHeader = 0;
};

} // namespace take
