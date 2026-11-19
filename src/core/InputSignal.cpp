#include "InputSignal.h"

namespace take {
namespace InputSignal {

QString key(Value signal)
{
    switch (signal) {
    case Connecting: return QStringLiteral("connecting");
    case Live: return QStringLiteral("live");
    case Lost: return QStringLiteral("lost");
    case None: break;
    }
    return {};
}

} // namespace InputSignal
} // namespace take
