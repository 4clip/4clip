#include "NdiMachineName.h"

#include <QSysInfo>

namespace airo::NdiMachineName {

QString thisComputer()
{
    return QSysInfo::machineHostName().section(QLatin1Char('.'), 0, 0).toUpper();
}

} // namespace airo::NdiMachineName
