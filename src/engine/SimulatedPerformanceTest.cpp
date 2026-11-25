#include "SimulatedPerformanceTest.h"

#include <cmath>

namespace fourclip {

namespace {

constexpr double MsPerSecond = 1000.0;
constexpr int HdHeight = 720;
constexpr int FullHdHeight = 1080;
constexpr double HdFrameMs = 5.5;
constexpr double FullHdFrameMs = 12.5;
constexpr double UltraHdFrameMs = 32.0;
constexpr double CpuPerFrameMsPerFps = 1.0 / 40.0; // 1080p30: 12,5 ms × 30 / 40 ≈ 9 % de CPU

double frameMsFor(int height)
{
    if (height <= HdHeight)
        return HdFrameMs;
    if (height <= FullHdHeight)
        return FullHdFrameMs;
    return UltraHdFrameMs;
}

} // namespace

SimulatedPerformanceTest::SimulatedPerformanceTest(Engine *engine)
    : QObject(engine)
    , m_engine(engine)
{
    m_timer.setInterval(TickMs);
    connect(&m_timer, &QTimer::timeout, this, &SimulatedPerformanceTest::tick);
}

FormatMeasurement SimulatedPerformanceTest::sampleFor(const VideoFormat &format)
{
    FormatMeasurement sample;
    sample.format = format;
    sample.frameCostMs = frameMsFor(format.height);
    sample.cpuPercent = sample.frameCostMs * format.fps * CpuPerFrameMsPerFps;
    sample.frames = qint64(std::lround(format.fps * FormatMs / MsPerSecond));
    return sample;
}

void SimulatedPerformanceTest::start(const PerformanceTestRequest &request)
{
    if (running())
        return;
    if (request.formats.isEmpty()) {
        finish(true);
        return;
    }
    m_formats = request.formats;
    m_sampled = 0;
    m_clock.start();
    m_timer.start();
    emit m_engine->performanceTestProgress(0, 0.0, int(std::ceil(m_formats.size() * FormatMs / MsPerSecond)));
}

void SimulatedPerformanceTest::cancel()
{
    if (running())
        finish(false);
}

void SimulatedPerformanceTest::tick()
{
    const qint64 totalMs = qint64(m_formats.size()) * FormatMs;
    const qint64 elapsedMs = qMin(m_clock.elapsed(), totalMs);
    while (m_sampled < m_formats.size() && elapsedMs >= qint64(m_sampled + 1) * FormatMs)
        emit m_engine->performanceTestMeasured(sampleFor(m_formats.at(m_sampled++)));
    if (m_sampled == m_formats.size()) {
        finish(true);
        return;
    }
    const int secondsLeft = int(std::ceil(double(totalMs - elapsedMs) / MsPerSecond));
    emit m_engine->performanceTestProgress(m_sampled, double(elapsedMs) / double(totalMs), secondsLeft);
}

void SimulatedPerformanceTest::finish(bool completed)
{
    m_timer.stop();
    m_formats.clear();
    emit m_engine->performanceTestFinished(completed);
}

} // namespace fourclip
