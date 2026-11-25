#include "PerformanceStats.h"

namespace fourclip {

PerformanceStats::PerformanceStats(Engine *engine, QObject *parent)
    : QObject(parent)
{
    Q_ASSERT(engine);
    connect(engine, &Engine::statsUpdated, this, [this](double fps, double renderMs, double cpu, double gpu) {
        m_fps = fps;
        m_renderMs = renderMs;
        m_cpu = cpu;
        m_gpu = gpu;
        emit changed();
    });
}

} // namespace fourclip
