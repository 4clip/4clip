#include "PluginPlatform.h"

#include <QtGlobal>

namespace fourclip::plugin::packages::PluginPlatform {

QString current()
{
#if defined(Q_OS_MACOS) && defined(Q_PROCESSOR_ARM_64)
    return QStringLiteral("macos-arm64");
#elif defined(Q_OS_MACOS) && defined(Q_PROCESSOR_X86_64)
    return QStringLiteral("macos-x64");
#elif defined(Q_OS_WIN) && defined(Q_PROCESSOR_X86_64)
    return QStringLiteral("windows-x64");
#elif defined(Q_OS_LINUX) && defined(Q_PROCESSOR_X86_64)
    return QStringLiteral("linux-x64");
#elif defined(Q_OS_LINUX) && defined(Q_PROCESSOR_ARM_64)
    return QStringLiteral("linux-arm64");
#else
    return {};
#endif
}

} // namespace fourclip::plugin::packages::PluginPlatform
