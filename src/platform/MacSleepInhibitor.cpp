#include "MacSleepInhibitor.h"

#include "Logging.h"

#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/pwr_mgt/IOPMLib.h>

namespace fourclip {

MacSleepInhibitor::~MacSleepInhibitor()
{
    release();
}

bool MacSleepInhibitor::inhibit(const QString &reason)
{
    if (active())
        return true;
    CFStringRef name = reason.toCFString();
    IOPMAssertionID assertion = kIOPMNullAssertionID;
    const IOReturn result = IOPMAssertionCreateWithName(kIOPMAssertionTypePreventUserIdleDisplaySleep,
                                                        kIOPMAssertionLevelOn, name, &assertion);
    CFRelease(name);
    if (result != kIOReturnSuccess) {
        qCWarning(lcApp) << "O macOS não deixou impedir o repouso, código" << result;
        return false;
    }
    m_assertion = assertion;
    qCInfo(lcApp) << "Repouso do computador impedido enquanto o 4clip estiver aberto";
    return true;
}

void MacSleepInhibitor::release()
{
    if (!active())
        return;
    IOPMAssertionRelease(m_assertion);
    m_assertion = NoAssertion;
    qCInfo(lcApp) << "Repouso do computador liberado";
}

} // namespace fourclip
