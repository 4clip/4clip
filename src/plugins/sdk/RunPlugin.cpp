#include "RunPlugin.h"

#include "ChannelInvite.h"
#include "PluginRunner.h"
#include "SdkLogging.h"

#include <QCoreApplication>

#include <memory>

namespace fourclip::plugin::sdk {

int runPlugin(int argc, char **argv, FourclipPlugin &plugin)
{
    std::unique_ptr<QCoreApplication> ownApp;
    if (!QCoreApplication::instance())
        ownApp = std::make_unique<QCoreApplication>(argc, argv);
    const std::optional<ChannelInvite> invite = ChannelInvite::read();
    if (!invite) {
        qCCritical(lcPluginSdk) << "Sem convite do 4clip na entrada padrão: o plugin só roda iniciado pelo 4clip.";
        return ExitNoInvite;
    }
    PluginRunner runner(plugin);
    if (!runner.connectToFourclip(*invite))
        return ExitRefused;
    return QCoreApplication::exec();
}

} // namespace fourclip::plugin::sdk
