#include "NdiMachineName.h"

#include <QSysInfo>

namespace fourclip::NdiMachineName {

QString thisComputer()
{
    return QSysInfo::machineHostName().section(QLatin1Char('.'), 0, 0).toUpper();
}

} // namespace fourclip::NdiMachineName
