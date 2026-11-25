#pragma once

#include "AudioSettings.h"
#include "MasterBusFeed.h"
#include "PeakLimiter.h"

#include <atomic>
#include <cstddef>
#include <cstdint>

#include <obs.h>

namespace fourclip {

// O Master do 4clip: um audio_t próprio (audio_output_open) com a soma da mixagem 0 da libobs
// passada pelo limiter de pico. A libobs não tem filtro na soma de uma mixagem; então o 4clip
// pega a mixagem 0 sem o corte em ±1 (raw callback com allow_clipping), leva pela MasterBusFeed
// até a thread deste audio_t, aplica o PeakLimiter e entrega com os timestamps originais aos
// encoders do Master (transmissão, gravação, replay, MultiCorder), ao loudness e aos fones no
// Master. Os buses A–E e o monitoramento da libobs não passam por aqui.
//
// Custa uma thread e PrefillBlocks blocos (~43 ms a 48 kHz) mais LookaheadMs de atraso de
// relógio; os timestamps vão junto, então som e vídeo continuam alinhados. Os callbacks não
// alocam, não travam e não logam. Destruir depois de tudo o que se liga a audio() (encoders,
// capturas) e antes do obs_shutdown.
class ObsMasterBus
{
public:
    explicit ObsMasterBus(int sampleRate);
    ~ObsMasterBus();
    ObsMasterBus(const ObsMasterBus &) = delete;
    ObsMasterBus &operator=(const ObsMasterBus &) = delete;

    // nullptr se a libobs recusou abrir (quem usa cai no áudio da libobs, sem limiter).
    audio_t *audio() const { return m_audio; }
    // Liga o limiter e o teto. Qualquer thread; vale no próximo bloco.
    void setSettings(const AudioSettings &settings);
    std::uint64_t underruns() const { return m_feed.underruns(); }
    std::uint64_t dropped() const { return m_feed.dropped(); }
    // Na thread do Qt (timer de estatísticas): avisa no log se a ponte perdeu ou inventou blocos.
    void logProblems();

private:
    static void push(void *param, std::size_t mix, audio_data *data);
    static bool pull(void *param, std::uint64_t startTs, std::uint64_t endTs, std::uint64_t *newTs,
                     std::uint32_t activeMixers, audio_output_data *mixes);
    bool produce(std::uint64_t *newTs, audio_output_data *mixes);

    MasterBusFeed m_feed;
    PeakLimiter m_limiter; // só a thread do audio_t mexe depois do construtor
    std::atomic<bool> m_limiterOn{false};
    std::atomic<float> m_ceilingDb{float(PeakLimiter::DefaultCeilingDb)};
    audio_t *m_audio = nullptr;
    std::uint64_t m_reportedUnderruns = 0;
    std::uint64_t m_reportedDropped = 0;
};

} // namespace fourclip
