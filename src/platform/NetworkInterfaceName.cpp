#include "NetworkInterfaceName.h"

#ifdef Q_OS_MACOS
#include <SystemConfiguration/SystemConfiguration.h>
#endif

namespace fourclip {

namespace {

#ifdef Q_OS_MACOS
QString macDisplayName(const QString &bsdName)
{
    const CFArrayRef all = SCNetworkInterfaceCopyAll();
    if (!all)
        return {};
    QString result;
    for (CFIndex i = 0; i < CFArrayGetCount(all) && result.isEmpty(); ++i) {
        const auto interface = static_cast<SCNetworkInterfaceRef>(CFArrayGetValueAtIndex(all, i));
        const CFStringRef bsd = SCNetworkInterfaceGetBSDName(interface);
        const CFStringRef display = SCNetworkInterfaceGetLocalizedDisplayName(interface);
        if (bsd && display && QString::fromCFString(bsd) == bsdName)
            result = QString::fromCFString(display);
    }
    CFRelease(all);
    return result;
}
#endif

} // namespace

QString networkInterfaceName(const QNetworkInterface &interface)
{
#ifdef Q_OS_MACOS
    const QString friendly = macDisplayName(interface.name());
    if (!friendly.isEmpty())
        return friendly;
#endif
    return interface.humanReadableName();
}

} // namespace fourclip
