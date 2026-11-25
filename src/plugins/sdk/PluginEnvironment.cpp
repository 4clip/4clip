#include "PluginEnvironment.h"

#include "BridgeProtocol.h"

#include <QtGlobal>

namespace fourclip::plugin::sdk {

int localServerPort()
{
    bool ok = false;
    const int port = qEnvironmentVariableIntValue(bridge::LocalServerPortVariable, &ok);
    constexpr int MaxPort = 65535;
    return ok && port > 0 && port <= MaxPort ? port : 0;
}

} // namespace fourclip::plugin::sdk
