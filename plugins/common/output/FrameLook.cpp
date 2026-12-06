#include "FrameLook.h"

#include "BlackAsAlpha.h"
#include "PluginHost.h"

namespace fourclip::plugincommon {

FrameLook::FrameLook(const plugin::PluginHost *host, const QString &framesDir)
    : m_host(host)
    , m_cacheDir(framesDir + QStringLiteral("/sem-preto"))
{
    Q_ASSERT(host);
}

RenderOptions FrameLook::sized(const RenderOptions &options) const
{
    RenderOptions sized = options;
    sized.size = m_host->frameSize();
    return sized;
}

PresentationSetting FrameLook::settingFor(const PresentationSetting &setting, const RenderOptions &options) const
{
    if (!options.transparentBackground || setting.backgroundImageFile.isEmpty())
        return setting;
    PresentationSetting look = setting;
    look.backgroundImageFile = BlackAsAlpha::fileFor(setting.backgroundImageFile, m_cacheDir);
    return look;
}

} // namespace fourclip::plugincommon
