#include "OutputHealth.h"

#include "OutputController.h"

#include <QLocale>
#include <QTime>

namespace fourclip {

namespace {

constexpr int MillisecondsPerSecond = 1000;
constexpr double KbpsPerMbps = 1000.0;

bool sameStats(const OutputStats &a, const OutputStats &b)
{
    return a.streamKbps == b.streamKbps && a.droppedFrames == b.droppedFrames && a.totalFrames == b.totalFrames;
}

} // namespace

OutputHealth::OutputHealth(Engine *engine, OutputController *output, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_output(output)
{
    Q_ASSERT(m_engine && m_output);
    connect(engine, &Engine::outputStatsUpdated, this, &OutputHealth::applyStats);
    connect(output, &OutputController::streamingChanged, this, &OutputHealth::applyStreamingState);
    m_clockTimer.setSingleShot(true);
    m_clockTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_clockTimer, &QTimer::timeout, this, &OutputHealth::refreshClock);
    refreshClock();
}

bool OutputHealth::live() const
{
    return m_output->streaming();
}

QString OutputHealth::bitrateText() const
{
    return live() ? formatBitrate(m_stats.streamKbps) : QString();
}

double OutputHealth::droppedPercent() const
{
    if (m_stats.totalFrames <= 0)
        return 0.0;
    return 100.0 * double(m_stats.droppedFrames) / double(m_stats.totalFrames);
}

// Abaixo de 1 Mb/s mostra kb/s inteiros; acima, Mb/s com uma casa (vírgula no pt-BR).
QString OutputHealth::formatBitrate(double kbps)
{
    const QLocale locale;
    if (kbps < KbpsPerMbps)
        return QStringLiteral("%1 kb/s").arg(locale.toString(qRound(qMax(0.0, kbps))));
    return QStringLiteral("%1 Mb/s").arg(locale.toString(kbps / KbpsPerMbps, 'f', 1));
}

void OutputHealth::applyStats(const OutputStats &stats)
{
    if (!live())
        return;
    // Parado: nada saindo, ou um dos destinos travado/reconectando (a soma esconderia).
    const bool stalled = stats.streamKbps <= 0.0 || stats.stalledTargets > 0;
    m_stalledSeconds = stalled ? m_stalledSeconds + 1 : 0;
    setStats(stats);
    updateLevel();
}

void OutputHealth::applyStreamingState()
{
    m_stalledSeconds = 0;
    setStats({});
    emit liveChanged();
    updateLevel();
}

void OutputHealth::setStats(const OutputStats &stats)
{
    if (sameStats(m_stats, stats))
        return;
    m_stats = stats;
    emit statsChanged();
}

void OutputHealth::updateLevel()
{
    const Level level = evaluateLevel();
    if (level == m_level)
        return;
    m_level = level;
    emit levelChanged();
}

OutputHealth::Level OutputHealth::evaluateLevel() const
{
    if (!live())
        return Level::Idle;
    if (m_stalledSeconds >= StalledSeconds)
        return Level::Bad;
    const double dropped = droppedPercent();
    if (dropped > BadDroppedPercent)
        return Level::Bad;
    if (dropped > WarningDroppedPercent)
        return Level::Warning;
    return Level::Good;
}

// Reagenda para a virada do próximo segundo, para o relógio não "pular" segundos.
void OutputHealth::refreshClock()
{
    const QTime now = QTime::currentTime();
    const QString text = QLocale().toString(now, QStringLiteral("HH:mm:ss"));
    if (text != m_clock) {
        m_clock = text;
        emit clockChanged();
    }
    m_clockTimer.start(MillisecondsPerSecond - now.msec());
}

} // namespace fourclip
