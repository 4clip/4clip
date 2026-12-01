#include "LogFolder.h"

#include "AppPaths.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace fourclip::LogFolder {

namespace {

// 4clip.log, 1 → 4clip.1.log
QString numbered(const QString &base, int index)
{
    if (index == 0)
        return base;
    const QFileInfo info(base);
    return QStringLiteral("%1.%2.%3").arg(info.completeBaseName()).arg(index).arg(info.suffix());
}

} // namespace

QString path()
{
    return AppPaths::dataFolder(QStringLiteral("logs"));
}

void rotate(const QString &folder, const QString &base, int kept)
{
    const QDir dir(folder);
    // O mais velho que sobra depois de girar é o kept-1 (o atual reabre como 4clip.log).
    QFile::remove(dir.filePath(numbered(base, kept - 1)));
    for (int index = kept - 2; index >= 0; --index) {
        const QString from = dir.filePath(numbered(base, index));
        if (QFile::exists(from))
            QFile::rename(from, dir.filePath(numbered(base, index + 1)));
    }
}

void keepNewest(const QString &folder, const QString &nameFilter, int kept)
{
    const QFileInfoList files = QDir(folder).entryInfoList({nameFilter}, QDir::Files, QDir::Time);
    for (qsizetype index = kept; index < files.size(); ++index)
        QFile::remove(files.at(index).absoluteFilePath());
}

} // namespace fourclip::LogFolder
