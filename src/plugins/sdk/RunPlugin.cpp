#include "RunPlugin.h"

#include "ChannelInvite.h"
#include "PluginRunner.h"
#include "SdkLogging.h"

#include <QCoreApplication>

#include <memory>

namespace airo::plugin::sdk {

int runPlugin(int argc, char **argv, AiroPlugin &plugin)
{
    std::unique_ptr<QCoreApplication> ownApp;
    if (!QCoreApplication::instance())
        ownApp = std::make_unique<QCoreApplication>(argc, argv);
    const std::optional<ChannelInvite> invite = ChannelInvite::read();
    if (!invite) {
        qCCritical(lcPluginSdk) << "Sem convite do Airo na entrada padrão: o plugin só roda iniciado pelo Airo.";
        return ExitNoInvite;
    }
    PluginRunner runner(plugin);
    if (!runner.connectToAiro(*invite))
        return ExitRefused;
    return QCoreApplication::exec();
}

} // namespace airo::plugin::sdk
