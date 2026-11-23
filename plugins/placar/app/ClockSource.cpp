#include "ClockSource.h"

#include <QDateTime>
#include <QElapsedTimer>

#include <memory>

namespace take::placar {

ClockSource ClockSource::system()
{
    auto timer = std::make_shared<QElapsedTimer>();
    timer->start();
    return ClockSource {[timer] { return timer->elapsed(); }, [] { return QDateTime::currentMSecsSinceEpoch(); }};
}

} // namespace take::placar
