#include "ClockSource.h"

#include <QDateTime>
#include <QElapsedTimer>

#include <memory>

namespace fourclip::placar {

ClockSource ClockSource::system()
{
    auto timer = std::make_shared<QElapsedTimer>();
    timer->start();
    return ClockSource {[timer] { return timer->elapsed(); }, [] { return QDateTime::currentMSecsSinceEpoch(); }};
}

} // namespace fourclip::placar
