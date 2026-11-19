#include "RunPlugin.h"

#include "ChannelInvite.h"
#include "PluginRunner.h"
#include "SdkLogging.h"

#include <QCoreApplication>

#include <memory>

namespace take::plugin::sdk {

int runPlugin(int argc, char **argv, TakePlugin &plugin)
{
    std::unique_ptr<QCoreApplication> ownApp;
    if (!QCoreApplication::instance())
        ownApp = std::make_unique<QCoreApplication>(argc, argv);
    const std::optional<ChannelInvite> invite = ChannelInvite::read();
    if (!invite) {
        qCCritical(lcPluginSdk) << "Sem convite do Take na entrada padrão: o plugin só roda iniciado pelo Take.";
        return ExitNoInvite;
    }
    PluginRunner runner(plugin);
    if (!runner.connectToTake(*invite))
        return ExitRefused;
    return QCoreApplication::exec();
}

} // namespace take::plugin::sdk
