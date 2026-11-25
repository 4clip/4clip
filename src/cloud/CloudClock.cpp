#include "CloudClock.h"

#include <QTimer>

#include <algorithm>
#include <chrono>
#include <utility>

namespace fourclip {

QtCloudClock::QtCloudClock()
{
    m_elapsed.start();
}

void QtCloudClock::schedule(qint64 delayMs, QObject *context, std::function<void()> task)
{
    QTimer::singleShot(std::chrono::milliseconds(std::max<qint64>(0, delayMs)), context, std::move(task));
}

} // namespace fourclip
