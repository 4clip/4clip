#include "SyncSchedule.h"

namespace airo::meuhinario {

SyncSchedule::SyncSchedule(std::chrono::milliseconds interval, std::function<void()> tick, QObject *parent)
    : QObject(parent)
    , m_tick(std::move(tick))
{
    m_timer.setInterval(interval);
    QObject::connect(&m_timer, &QTimer::timeout, this, [this] {
        if (m_tick)
            m_tick();
    });
    m_timer.start();
}

} // namespace airo::meuhinario
