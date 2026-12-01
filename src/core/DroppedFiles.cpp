#include "DroppedFiles.h"

#include "MediaItem.h"
#include "SlideFiles.h"

#include <QCollator>
#include <QDir>
#include <QFileInfo>
#include <QLocale>

#include <algorithm>

namespace fourclip {

bool DroppedFiles::kindOf(const QString &path, InputKind::Value *kind)
{
    if (SlideFiles::accepts(path)) {
        *kind = InputKind::Slides;
        return true;
    }
    MediaItem::Type type;
    if (!MediaItem::typeOf(path, &type))
        return false;
    *kind = type == MediaItem::Type::Image ? InputKind::Image : InputKind::Video;
    return true;
}

DroppedFiles DroppedFiles::fromPaths(const QStringList &paths)
{
    DroppedFiles result;
    for (const QString &path : paths)
        result.addPath(path);
    return result;
}

void DroppedFiles::addPath(const QString &path)
{
    const QFileInfo info(path);
    InputKind::Value kind;
    if (info.isDir())
        addFolder(path);
    else if (info.isFile() && kindOf(path, &kind))
        accepted.append({info.absoluteFilePath(), kind});
    else
        skipped.append(info.fileName().isEmpty() ? path : info.fileName());
}

void DroppedFiles::addFolder(const QString &path)
{
    QStringList names = QDir(path).entryList(QDir::Files | QDir::Readable);
    QCollator collator(QLocale::c());
    collator.setNumericMode(true);
    std::sort(names.begin(), names.end(), collator);

    const qsizetype before = accepted.size();
    InputKind::Value kind;
    for (const QString &name : names) {
        const QString file = QDir(path).absoluteFilePath(name);
        if (kindOf(file, &kind))
            accepted.append({file, kind});
    }
    if (accepted.size() == before)
        skipped.append(QFileInfo(path).fileName());
}

} // namespace fourclip
