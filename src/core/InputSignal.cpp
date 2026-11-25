#include "InputSignal.h"

namespace fourclip {
namespace InputSignal {

QString key(Value signal)
{
    switch (signal) {
    case Connecting: return QStringLiteral("connecting");
    case Live: return QStringLiteral("live");
    case Lost: return QStringLiteral("lost");
    case PortInUse:
    case AddressMissing: return QStringLiteral("failed");
    case None: break;
    }
    return {};
}

QString reason(Value signal)
{
    switch (signal) {
    case PortInUse: return QStringLiteral("port_in_use");
    case AddressMissing: return QStringLiteral("address_missing");
    default: return {};
    }
}

} // namespace InputSignal
} // namespace fourclip
