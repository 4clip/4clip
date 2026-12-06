#include "SlidePageFolder.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

namespace fourclip {
namespace SlidePageFolder {

namespace {

constexpr int PageDigits = 3; // page-001.png: a ordem dos nomes é a das páginas

QString markerPath(const QString &folder)
{
    return folder + QStringLiteral("/pages.txt");
}

int markedCount(const QString &folder)
{
    QFile marker(markerPath(folder));
    if (!marker.open(QIODevice::ReadOnly))
        return 0;
    bool read = false;
    const int count = marker.readAll().trimmed().toInt(&read);
    return read && count > 0 ? count : 0;
}

} // namespace

QString pagePath(const QString &folder, int index)
{
    return QStringLiteral("%1/page-%2.png").arg(folder).arg(index + 1, PageDigits, 10, QLatin1Char('0'));
}

QStringList pages(const QString &folder)
{
    const int count = markedCount(folder);
    QStringList paths;
    for (int index = 0; index < count; ++index) {
        const QString path = pagePath(folder, index);
        if (!QFileInfo::exists(path))
            return {};
        paths.append(path);
    }
    return paths;
}

int writtenCount(const QString &folder)
{
    int count = 0;
    while (QFileInfo::exists(pagePath(folder, count)))
        ++count;
    return count;
}

bool markComplete(const QString &folder, int count)
{
    if (count <= 0)
        return false;
    QSaveFile marker(markerPath(folder));
    return marker.open(QIODevice::WriteOnly) && marker.write(QByteArray::number(count)) > 0 && marker.commit();
}

void reset(const QString &folder)
{
    QDir(folder).removeRecursively();
    QDir().mkpath(folder);
}

} // namespace SlidePageFolder
} // namespace fourclip
