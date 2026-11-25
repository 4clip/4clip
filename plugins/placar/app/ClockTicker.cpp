#include "ClockTicker.h"

namespace fourclip::placar {

ClockTicker::ClockTicker(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(IntervalMs);
    m_timer.setTimerType(Qt::PreciseTimer); // a virada do segundo não deve atrasar
    connect(&m_timer, &QTimer::timeout, this, &ClockTicker::ticked);
}

void ClockTicker::start()
{
    if (!m_timer.isActive())
        m_timer.start();
}

void ClockTicker::stop()
{
    m_timer.stop();
}

} // namespace fourclip::placar
