#include "ObsBenchMeter.h"

#include "Logging.h"

#include <algorithm>

namespace fourclip {

namespace {

constexpr double NsPerMs = 1'000'000.0;
constexpr double FallbackFps = 30.0;

double averageFrameMs()
{
    return double(obs_get_average_frame_time_ns()) / NsPerMs;
}

} // namespace

ObsBenchMeter::ObsBenchMeter() = default;

ObsBenchMeter::~ObsBenchMeter()
{
    end();
}

void ObsBenchMeter::begin()
{
    end();
    m_cpu = os_cpu_usage_info_start();
}

void ObsBenchMeter::end()
{
    m_video = nullptr;
    m_gpu = nullptr;
    if (m_cpu)
        os_cpu_usage_info_destroy(m_cpu);
    m_cpu = nullptr;
}

void ObsBenchMeter::markBaseline()
{
    m_baselineFrameMs = averageFrameMs();
    m_baselineCpu = m_cpu ? os_cpu_usage_info_query(m_cpu) : 0.0;
    qCInfo(lcEngine) << "Teste de desempenho, base:" << m_baselineFrameMs << "ms por tique," << m_baselineCpu
                     << "% de CPU";
}

void ObsBenchMeter::beginWindow(video_t *video, ObsGpuProfiler *gpu)
{
    m_video = video;
    m_gpu = gpu;
    if (m_gpu)
        m_gpu->restart();
    m_start = read();
    m_tickMs = {};
    if (m_cpu)
        os_cpu_usage_info_query(m_cpu); // começa a contar daqui
}

void ObsBenchMeter::sample()
{
    m_tickMs.add(averageFrameMs());
}

FormatMeasurement ObsBenchMeter::finish(const VideoFormat &format, bool encoded)
{
    const Counters now = read();
    const double windowCpu = m_cpu ? os_cpu_usage_info_query(m_cpu) : 0.0;
    const double threadMs = std::max(0.0, m_tickMs.value(averageFrameMs()) - m_baselineFrameMs);
    const double fps = renderFps();

    FormatMeasurement measurement;
    measurement.format = format;
    measurement.gpuMs = m_gpu ? m_gpu->averageMs() : -1.0;
    measurement.frameCostMs = std::max(measurement.gpuMs, threadMs);
    measurement.cpuPercent = std::max(0.0, windowCpu - m_baselineCpu) * format.fps / fps;
    measurement.frames = now.frames - m_start.frames;
    measurement.droppedFrames = (now.lagged - m_start.lagged) + (now.skipped - m_start.skipped);
    measurement.measuredFps = fps;
    measurement.encoded = encoded;
    log(measurement, threadMs, now.lagged - m_start.lagged);
    m_video = nullptr;
    m_gpu = nullptr;
    return measurement;
}

void ObsBenchMeter::log(const FormatMeasurement &measurement, double threadMs, qint64 lagged)
{
    qCInfo(lcEngine).nospace() << "Teste de desempenho " << FormatMeasurement::formatName(measurement.format)
                               << " a " << measurement.measuredFps << " fps: GPU " << measurement.gpuMs
                               << " ms, thread de vídeo +" << threadMs << " ms, CPU " << measurement.cpuPercent
                               << "%, " << measurement.droppedFrames << " de " << measurement.frames
                               << " quadros perdidos (" << lagged << " atrasados no render)"
                               << (measurement.encoded ? "" : ", sem o encoder");
}

ObsBenchMeter::Counters ObsBenchMeter::read() const
{
    Counters counters;
    counters.frames = obs_get_total_frames();
    counters.lagged = obs_get_lagged_frames();
    counters.skipped = m_video ? video_output_get_skipped_frames(m_video) : 0;
    return counters;
}

double ObsBenchMeter::renderFps()
{
    obs_video_info ovi{};
    if (!obs_get_video_info(&ovi) || ovi.fps_den == 0 || ovi.fps_num == 0)
        return FallbackFps;
    return double(ovi.fps_num) / double(ovi.fps_den);
}

} // namespace fourclip
