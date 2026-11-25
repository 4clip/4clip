#pragma once

#include "FormatMeasurement.h"
#include "ObsGpuProfiler.h"

#include <obs.hpp>

#include <util/platform.h>


namespace fourclip {

// Medidas do teste de desempenho na libobs, para um formato de cada vez:
//   - GPU: tempo de GPU da cena de teste por quadro (ObsGpuProfiler: consultas de tempo da GPU
//     postas e lidas pela própria thread de vídeo, sem segurar o contexto gráfico);
//   - thread de vídeo: o quanto o tique (obs_get_average_frame_time_ns) subiu sobre a linha de
//     base sem o teste — pega o render, a conversão e a cópia para o encoder;
//   - custo do quadro: o maior dos dois (o gargalo, que vai para o veredito);
//   - quadros: tiques da thread de vídeo, atrasados (obs_get_lagged_frames) e pulados pelo
//     encoder no vídeo do teste (video_output_get_skipped_frames). Nada da medida segura a
//     thread de vídeo, então atraso aqui é do computador, não do teste se medindo;
//   - CPU: do processo (os_cpu_usage_info), menos a linha de base: só o que o teste acrescentou.
// O teste sai na cadência do program (measuredFps); a CPU é levada para a taxa do formato (o
// custo do quadro já é por quadro) e o formato mais rápido que o program fica marcado como
// estimado (FormatMeasurement::isExtrapolated).
class ObsBenchMeter
{
public:
    ObsBenchMeter();
    ~ObsBenchMeter();
    ObsBenchMeter(const ObsBenchMeter &) = delete;
    ObsBenchMeter &operator=(const ObsBenchMeter &) = delete;

    void begin();
    void end();
    // Fim do período sem teste: guarda tempo de tique e CPU de base.
    void markBaseline();
    // Começo, amostras (a cada tique do teste) e fim da medida de um formato.
    // `video`: o vídeo do canvas do teste (o do encoder); `gpu`: o medidor da cena dele.
    void beginWindow(video_t *video, ObsGpuProfiler *gpu);
    void sample();
    // `encoded`: o encoder do teste ficou ligado até aqui.
    FormatMeasurement finish(const VideoFormat &format, bool encoded);

private:
    struct Counters
    {
        qint64 frames = 0;
        qint64 lagged = 0;
        qint64 skipped = 0;
    };

    struct Average
    {
        double sum = 0.0;
        int count = 0;
        void add(double value)
        {
            sum += value;
            ++count;
        }
        double value(double fallback) const { return count > 0 ? sum / count : fallback; }
    };

    Counters read() const;
    static void log(const FormatMeasurement &measurement, double threadMs, qint64 lagged);
    static double renderFps();

    os_cpu_usage_info_t *m_cpu = nullptr;
    video_t *m_video = nullptr;
    ObsGpuProfiler *m_gpu = nullptr; // do ObsBenchScene, que vive mais que a janela
    double m_baselineFrameMs = 0.0;
    double m_baselineCpu = 0.0;
    Counters m_start;
    Average m_tickMs;
};

} // namespace fourclip
