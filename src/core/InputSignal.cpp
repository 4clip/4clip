#include "InputSignal.h"

namespace take {
namespace InputSignal {

QString key(Value signal)
{
    switch (signal) {
    case Connecting: return QStringLiteral("connecting");
    case Live: return QStringLiteral("live");
    case Lost: return QStringLiteral("lost");
    case PortInUse: return QStringLiteral("failed");
    case None: break;
    }
    return {};
}

QString reason(Value signal)
{
    return signal == PortInUse ? QStringLiteral("port_in_use") : QString();
}

} // namespace InputSignal
} // namespace take
