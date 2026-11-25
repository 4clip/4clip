#pragma once

#include "Engine.h"

#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QTimer>

namespace fourclip {

// Teste de desempenho do motor simulado: sem vídeo de verdade, devolve números fixos e
// plausíveis (os de um notebook médio: 720p e 1080p30 com folga, 1080p60 no limite, 4K não),
// rápido, para a tela funcionar sem a libobs. Avisa pelos sinais do `engine`.
class SimulatedPerformanceTest : public QObject
{
    Q_OBJECT

public:
    static constexpr int FormatMs = 400;
    static constexpr int TickMs = 100;

    explicit SimulatedPerformanceTest(Engine *engine);

    void start(const PerformanceTestRequest &request);
    void cancel();
    bool running() const { return m_timer.isActive(); }

    // O que o teste simulado "mede" num formato.
    static FormatMeasurement sampleFor(const VideoFormat &format);

private:
    void tick();
    void finish(bool completed);

    QPointer<Engine> m_engine;
    QTimer m_timer;
    QElapsedTimer m_clock;
    QList<VideoFormat> m_formats;
    int m_sampled = 0;
};

} // namespace fourclip
