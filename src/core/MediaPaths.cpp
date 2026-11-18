#include "MediaPaths.h"

#include <QDir>
#include <QFileInfo>

namespace take {
namespace MediaPaths {

namespace {

const QString FileKey = QStringLiteral("file");
const QString ItemsKey = QStringLiteral("items");

bool mapValue(QVariantMap &map, const PathMap &pathMap)
{
    const QString file = map.value(FileKey).toString();
    if (file.isEmpty())
        return false;
    const QString mapped = pathMap(file);
    if (mapped == file)
        return false;
    map.insert(FileKey, mapped);
    return true;
}

bool mapItems(QVariantMap &settings, const PathMap &map)
{
    if (!settings.contains(ItemsKey))
        return false;
    QVariantList items = settings.value(ItemsKey).toList();
    bool changed = false;
    for (QVariant &value : items) {
        QVariantMap item = value.toMap();
        if (mapValue(item, map)) {
            value = item;
            changed = true;
        }
    }
    if (changed)
        settings.insert(ItemsKey, items);
    return changed;
}

} // namespace

QStringList filesOf(const QVariantMap &settings)
{
    QStringList files;
    // Só lê: o mapa devolve o mesmo caminho e guarda cada um.
    QVariantMap copy = settings;
    mapFiles(copy, [&files](const QString &file) {
        files.append(file);
        return file;
    });
    return files;
}

QStringList filesOf(const Input &input)
{
    return filesOf(input.settings);
}

QStringList filesOf(const QList<Input> &inputs)
{
    QStringList files;
    for (const Input &input : inputs) {
        for (const QString &file : filesOf(input)) {
            if (!files.contains(file))
                files.append(file);
        }
    }
    return files;
}

bool mapFiles(QVariantMap &settings, const PathMap &map)
{
    const bool fileChanged = mapValue(settings, map);
    const bool itemsChanged = mapItems(settings, map);
    return fileChanged || itemsChanged;
}

bool mapFiles(Input &input, const PathMap &map)
{
    return mapFiles(input.settings, map);
}

void mapFiles(QList<Input> &inputs, const PathMap &map)
{
    for (Input &input : inputs)
        mapFiles(input, map);
}

QString relativeTo(const QString &file, const QString &folder)
{
    if (file.isEmpty() || folder.isEmpty() || QDir::isRelativePath(file))
        return file;
    const QString base = QDir::cleanPath(QFileInfo(folder).absoluteFilePath()) + QLatin1Char('/');
    const QString clean = QDir::cleanPath(file);
    return clean.startsWith(base) ? clean.mid(base.size()) : file;
}

QString resolve(const QString &file, const QString &folder)
{
    if (file.isEmpty() || folder.isEmpty() || !QDir::isRelativePath(file))
        return file;
    return QDir::cleanPath(QDir(folder).absoluteFilePath(file));
}

} // namespace MediaPaths
} // namespace take
