#include "SleepInhibitor.h"

#include <QtGlobal>

#ifdef Q_OS_MACOS
#include "MacSleepInhibitor.h"
#endif

namespace fourclip {

std::unique_ptr<SleepInhibitor> makeSystemSleepInhibitor()
{
#ifdef Q_OS_MACOS
    return std::make_unique<MacSleepInhibitor>();
#else
    return std::make_unique<NullSleepInhibitor>();
#endif
}

} // namespace fourclip
