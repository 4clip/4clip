#include "AppPaths.h"

#include <QFileInfo>
#include <QStandardPaths>

namespace take::AppPaths {

QString dataFolder(const QString &area)
{
    const QString settings = qEnvironmentVariable("TAKE_SETTINGS");
    return settings.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QLatin1Char('/') + area
        : QFileInfo(settings).absolutePath() + QLatin1Char('/') + QFileInfo(settings).completeBaseName()
            + QLatin1Char('-') + area;
}

QString dataFile(const QString &area, const QString &name)
{
    return dataFolder(area) + QLatin1Char('/') + name;
}

} // namespace take::AppPaths
