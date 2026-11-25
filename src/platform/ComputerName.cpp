#include "ComputerName.h"

#include <QSysInfo>

#ifdef Q_OS_MACOS
#include <SystemConfiguration/SystemConfiguration.h>
#endif

namespace fourclip {

namespace {

#ifdef Q_OS_MACOS
QString friendlyMacName()
{
    const CFStringRef name = SCDynamicStoreCopyComputerName(nullptr, nullptr);
    if (!name)
        return {};
    const QString result = QString::fromCFString(name);
    CFRelease(name);
    return result.trimmed();
}
#endif

} // namespace

QString computerName()
{
#ifdef Q_OS_MACOS
    const QString friendly = friendlyMacName();
    if (!friendly.isEmpty())
        return friendly;
#endif
    return QSysInfo::machineHostName();
}

} // namespace fourclip
