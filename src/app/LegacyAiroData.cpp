#include "LegacyAiroData.h"

#include "Logging.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace fourclip::LegacyAiroData {

bool migrateSettings(const QSettings &legacy, QSettings &current)
{
    const QStringList keys = legacy.allKeys();
    if (keys.isEmpty() || !current.allKeys().isEmpty())
        return false;
    for (const QString &key : keys)
        current.setValue(key, legacy.value(key));
    current.sync();
    return true;
}

bool migrateFolder(const QString &legacy, const QString &current)
{
    if (!QFileInfo(legacy).isDir() || QFileInfo::exists(current))
        return false;
    const QDir source(legacy);
    bool copied = QDir().mkpath(current);
    QDirIterator files(legacy, QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (files.hasNext()) {
        const QString file = files.next();
        const QString target = current + QLatin1Char('/') + source.relativeFilePath(file);
        copied = QDir().mkpath(QFileInfo(target).absolutePath()) && QFile::copy(file, target) && copied;
    }
    return copied;
}

QString legacyDataFolder(const QString &currentDataFolder)
{
    // Só o texto do caminho: a pasta atual ainda pode não existir.
    const QString base = QFileInfo(QFileInfo(currentDataFolder).absolutePath()).absolutePath();
    const QString name = QLatin1String(LegacyName);
    return base + QLatin1Char('/') + name + QLatin1Char('/') + name;
}

void migrate()
{
    if (qEnvironmentVariableIsSet("FOURCLIP_SETTINGS"))
        return;
    const QSettings legacy{QLatin1String(LegacyName), QLatin1String(LegacyName)};
    QSettings current;
    if (migrateSettings(legacy, current))
        qCInfo(lcApp) << "Configurações do Airo (0.1.x) copiadas para o 4clip";
    const QString data = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (migrateFolder(legacyDataFolder(data), data))
        qCInfo(lcApp) << "Dados do Airo (0.1.x) copiados para" << data;
}

} // namespace fourclip::LegacyAiroData
