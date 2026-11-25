#pragma once

#include "Engine.h"
#include "ObsBenchMeter.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTemporaryDir>
#include <QTimer>

#include <obs.hpp>

#include <functional>
#include <memory>

namespace fourclip {

class ObsBenchScene;

// Teste de desempenho na libobs. Um segundo de base sem nada a mais; depois, para cada formato,
// uma cena de teste num canvas próprio (ObsBenchScene) com o encoder da gravação ligado ao vídeo
// dele (e um AAC próprio, para não mexer nos do program) e uma saída ffmpeg_muxer para um
// arquivo temporário (.mov, apagado no fim), para o encoder trabalhar de verdade. Cada formato:
// 30% do tempo para estabilizar e o resto medindo (ObsBenchMeter). Se o encoder não liga ou cai
// no meio, a medida sai com encoded = false (o cartão avisa). Nada do program muda; ele só
// divide a GPU com o teste.
//
// Tudo na thread do Qt (um QTimer): sem callbacks da libobs.
class ObsPerformanceTest : public QObject
{
    Q_OBJECT

public:
    struct Callbacks
    {
        std::function<void(int formatIndex, double fraction, int secondsLeft)> progress;
        std::function<void(const FormatMeasurement &measurement)> measured;
        std::function<void(bool completed)> finished;
        std::function<void(const QString &reason)> failed;
    };

    static constexpr int MsPerSecond = 1000;
    static constexpr int BaselineMs = MsPerSecond;
    static constexpr int TickMs = 33; // animação da cena a ~30 quadros por segundo
    static constexpr double WarmupShare = 0.3;

    // Avisos que viram os sinais performanceTest* (e errorOccurred) do motor.
    static Callbacks reportingTo(Engine *engine);

    explicit ObsPerformanceTest(Callbacks callbacks, QObject *parent = nullptr);
    ~ObsPerformanceTest() override;

    void start(const PerformanceTestRequest &request);
    // Para e solta tudo na hora (avisa finished(false)). Sem teste rodando, não faz nada.
    void cancel();
    bool running() const { return m_timer.isActive(); }

private:
    struct Stage;

    void tick();
    void beginFormat(int index);
    void endFormat();
    std::unique_ptr<Stage> makeStage(const VideoFormat &format, QString *error);
    bool attachEncoder(Stage &stage, const VideoFormat &format);
    void reportProgress(qint64 elapsedMs);
    void finish(bool completed);
    void fail(const QString &reason);
    qint64 formatMs() const { return qint64(m_request.secondsPerFormat) * MsPerSecond; }
    qint64 formatStartMs(int index) const { return BaselineMs + index * formatMs(); }
    qint64 measureStartMs(int index) const;
    qint64 totalMs() const { return formatStartMs(int(m_request.formats.size())); }

    Callbacks m_callbacks;
    PerformanceTestRequest m_request;
    ObsBenchMeter m_meter;
    QTimer m_timer;
    QElapsedTimer m_clock;
    std::unique_ptr<QTemporaryDir> m_files;
    QString m_image;
    std::unique_ptr<Stage> m_stage;
    int m_index = -1; // -1: medindo a base
    bool m_measuring = false;
};

} // namespace fourclip
