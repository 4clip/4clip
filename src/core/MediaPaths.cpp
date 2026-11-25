#include "MediaPaths.h"

#include <QDir>
#include <QFileInfo>

namespace fourclip {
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

bool mapPath(QString &path, const PathMap &map)
{
    if (path.isEmpty())
        return false;
    const QString mapped = map(path);
    if (mapped == path)
        return false;
    path = mapped;
    return true;
}

void appendNew(QStringList &files, const QStringList &more)
{
    for (const QString &file : more) {
        if (!files.contains(file))
            files.append(file);
    }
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
    QStringList files = filesOf(input.settings);
    if (input.transition)
        files.append(filesOf(*input.transition));
    return files;
}

QStringList filesOf(const QList<Input> &inputs)
{
    QStringList files;
    for (const Input &input : inputs)
        appendNew(files, filesOf(input));
    return files;
}

// Só o Stinger usa arquivos: em outro tipo, os caminhos guardados (de quando o botão era
// Stinger, para voltar a ele sem escolher de novo) não contam como mídia do preset.
QStringList filesOf(const TransitionSpec &spec)
{
    QStringList files;
    if (spec.kind != TransitionKind::Stinger)
        return files;
    TransitionSpec copy = spec;
    mapFiles(copy, [&files](const QString &file) {
        files.append(file);
        return file;
    });
    return files;
}

QStringList filesOf(const TransitionButtons &buttons)
{
    QStringList files;
    for (const TransitionSpec &button : buttons)
        appendNew(files, filesOf(button));
    return files;
}

QStringList filesOf(const Project &project)
{
    QStringList files = filesOf(project.inputs);
    appendNew(files, filesOf(project.transitions));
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
    const bool settingsChanged = mapFiles(input.settings, map);
    const bool transitionChanged = input.transition && mapFiles(*input.transition, map);
    return settingsChanged || transitionChanged;
}

void mapFiles(QList<Input> &inputs, const PathMap &map)
{
    for (Input &input : inputs)
        mapFiles(input, map);
}

bool mapFiles(TransitionSpec &spec, const PathMap &map)
{
    const bool videoChanged = mapPath(spec.stinger.videoPath, map);
    const bool audioChanged = mapPath(spec.stinger.audioPath, map);
    return videoChanged || audioChanged;
}

void mapFiles(Project &project, const PathMap &map)
{
    mapFiles(project.inputs, map);
    for (TransitionSpec &button : project.transitions)
        mapFiles(button, map);
}

QString relativeTo(const QString &file, const QString &folder)
{
    if (file.isEmpty() || folder.isEmpty() || QDir::isRelativePath(file))
        return file;
    // Os dois absolutos do mesmo jeito: no Windows "/p" vira "C:/p" (unidade da pasta atual).
    const QString base = QDir::cleanPath(QFileInfo(folder).absoluteFilePath()) + QLatin1Char('/');
    const QString clean = QDir::cleanPath(QFileInfo(file).absoluteFilePath());
    return clean.startsWith(base) ? clean.mid(base.size()) : file;
}

QString resolve(const QString &file, const QString &folder)
{
    if (file.isEmpty() || folder.isEmpty() || !QDir::isRelativePath(file))
        return file;
    return QDir::cleanPath(QDir(folder).absoluteFilePath(file));
}

} // namespace MediaPaths
} // namespace fourclip
