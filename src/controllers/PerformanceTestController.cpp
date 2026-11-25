#include "PerformanceTestController.h"

#include "Logging.h"
#include "OnAirWatch.h"
#include "PerformanceResultModel.h"
#include "ReplayController.h"

#include <algorithm>

namespace fourclip {

namespace {

constexpr VideoFormat Hd30{1280, 720, 30.0};
constexpr VideoFormat FullHd30{1920, 1080, 30.0};
constexpr VideoFormat FullHd60{1920, 1080, 60.0};
constexpr VideoFormat UltraHd30{3840, 2160, 30.0};

} // namespace

PerformanceTestController::PerformanceTestController(const Services &services, QObject *parent)
    : QObject(parent)
    , m_engine(services.engine)
    , m_onAir(services.onAir)
    , m_replay(services.replay)
    , m_encoding(services.encoding)
    , m_clock(services.clock ? services.clock : [] { return QDateTime::currentDateTime(); })
    , m_store(services.settings)
    , m_results(new PerformanceResultModel(this))
{
    Q_ASSERT(services.engine);
    const PerformanceTestStore::Result saved = m_store.load();
    m_testedAt = saved.testedAt;
    m_results->setSamples(saved.samples);
    connect(m_engine, &Engine::performanceTestProgress, this, &PerformanceTestController::onProgress);
    connect(m_engine, &Engine::performanceTestMeasured, this, &PerformanceTestController::onSampled);
    connect(m_engine, &Engine::performanceTestFinished, this, &PerformanceTestController::onFinished);
    watchOnAir(services);
    m_lastBlocker = blocker();
}

void PerformanceTestController::watchOnAir(const Services &services)
{
    const auto changed = [this] {
        cancelIfBlocked();
        const QString now = blocker();
        if (now == m_lastBlocker)
            return;
        m_lastBlocker = now;
        emit blockerChanged();
    };
    if (services.onAir)
        connect(services.onAir, &OnAirWatch::onAirChanged, this, changed);
    if (services.replay)
        connect(services.replay, &ReplayController::activeChanged, this, changed);
}

QList<VideoFormat> PerformanceTestController::testedFormats()
{
    return {Hd30, FullHd30, FullHd60, UltraHd30};
}

QString PerformanceTestController::blocker() const
{
    if (m_onAir && m_onAir->onAir())
        return QStringLiteral("onAir");
    if (m_replay && m_replay->active())
        return QStringLiteral("replay");
    return {};
}

bool PerformanceTestController::hasResults() const
{
    return m_results->rowCount() > 0;
}

const QList<FormatMeasurement> &PerformanceTestController::samples() const
{
    return m_results->samples();
}

void PerformanceTestController::start()
{
    if (m_running || !m_engine || !blocker().isEmpty()) {
        qCDebug(lcEngine) << "Teste de desempenho recusado:" << (m_running ? QStringLiteral("já rodando") : blocker());
        return;
    }
    m_formats = testedFormats();
    m_taken.clear();
    m_running = true;
    emit runningChanged();
    setProgress(0.0, FormatMeasurement::formatName(m_formats.constFirst()), int(m_formats.size()) * SecondsPerFormat);
    qCInfo(lcEngine) << "Teste de desempenho:" << m_formats.size() << "formatos";
    m_engine->startPerformanceTest({m_formats, SecondsPerFormat, m_encoding ? m_encoding() : OutputEncoding{}});
}

void PerformanceTestController::cancel()
{
    if (!m_running)
        return;
    qCInfo(lcEngine) << "Teste de desempenho cancelado";
    if (m_engine)
        m_engine->cancelPerformanceTest();
    if (m_running) // o motor ainda não confirmou: avisos que chegarem depois são ignorados
        endRun();
}

void PerformanceTestController::cancelIfBlocked()
{
    if (m_running && !blocker().isEmpty())
        cancel();
}

void PerformanceTestController::onProgress(int formatIndex, double fraction, int secondsLeft)
{
    if (!m_running || formatIndex < 0 || formatIndex >= m_formats.size())
        return;
    setProgress(std::clamp(fraction, 0.0, 1.0), FormatMeasurement::formatName(m_formats.at(formatIndex)),
                qMax(0, secondsLeft));
}

void PerformanceTestController::onSampled(const FormatMeasurement &sample)
{
    if (m_running && sample.isValid() && m_taken.size() < m_formats.size())
        m_taken.append(sample);
}

// Só um teste inteiro substitui o anterior.
void PerformanceTestController::onFinished(bool completed)
{
    if (!m_running)
        return;
    if (completed && m_taken.size() == m_formats.size()) {
        m_testedAt = m_clock();
        m_results->setSamples(m_taken);
        m_store.save({m_testedAt, m_taken});
        emit resultsChanged();
        qCInfo(lcEngine) << "Teste de desempenho concluído";
    }
    endRun();
}

void PerformanceTestController::setProgress(double fraction, const QString &format, int secondsLeft)
{
    if (qFuzzyCompare(1.0 + fraction, 1.0 + m_progress) && format == m_currentFormat && secondsLeft == m_secondsLeft)
        return;
    m_progress = fraction;
    m_currentFormat = format;
    m_secondsLeft = secondsLeft;
    emit progressChanged();
}

void PerformanceTestController::endRun()
{
    m_running = false;
    m_formats.clear();
    m_taken.clear();
    setProgress(0.0, {}, 0);
    emit runningChanged();
}

} // namespace fourclip
