#include "UiStallWatch.h"

#include "Logging.h"

namespace fourclip {

UiStallWatch::UiStallWatch(QObject *parent)
    : QObject(parent)
{
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(TickMs);
    connect(&m_timer, &QTimer::timeout, this, &UiStallWatch::tick);
    m_clock.start();
    m_timer.start();
}

void UiStallWatch::tick()
{
    const qint64 now = m_clock.elapsed();
    m_tally.add(now - m_lastTickMs - TickMs);
    m_lastTickMs = now;
    if (now - m_lastReportMs >= ReportMs) {
        report();
        m_lastReportMs = now;
    }
}

void UiStallWatch::report()
{
    const std::optional<StallTally::Report> stalled = m_tally.take();
    if (!stalled)
        return;
    qCWarning(lcApp).noquote() << QStringLiteral("Interface travou: a maior parada levou %1 ms (%2 acima de %3 ms)")
                                      .arg(stalled->longestMs)
                                      .arg(stalled->stalls)
                                      .arg(StallTally::StallMs);
}

} // namespace fourclip
