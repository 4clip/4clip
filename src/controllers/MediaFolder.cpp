#include "MediaFolder.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStorageInfo>

#include <utility>

namespace fourclip {

namespace {

constexpr double BytesPerGigabyte = 1000.0 * 1000.0 * 1000.0;

} // namespace

bool MediaFolder::isUsable(const QString &path)
{
    if (path.isEmpty())
        return false;
    const QFileInfo info(path);
    return info.isDir() && info.isReadable() && info.isExecutable();
}

MediaFolder::MediaFolder(QString fallback)
    : m_fallback(std::move(fallback))
{
}

QString MediaFolder::systemDefault()
{
    const QString movies = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    if (isUsable(movies))
        return movies;
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

QString MediaFolder::path() const
{
    return isUsable(m_chosen) ? m_chosen : m_fallback;
}

bool MediaFolder::missing() const
{
    return !m_chosen.isEmpty() && !isUsable(m_chosen);
}

bool MediaFolder::unreadable() const
{
    return missing() && QFileInfo(m_chosen).isDir();
}

QString MediaFolder::label() const
{
    const QString folder = QDir::cleanPath(path());
    const QString home = QDir::homePath();
    if (folder == home)
        return QStringLiteral("~");
    if (folder.startsWith(home + QLatin1Char('/')))
        return QLatin1Char('~') + folder.mid(home.size());
    return folder;
}

int MediaFolder::freeGigabytes() const
{
    const QStorageInfo storage(path());
    if (!storage.isValid() || !storage.isReady())
        return -1;
    return static_cast<int>(static_cast<double>(storage.bytesAvailable()) / BytesPerGigabyte);
}

} // namespace fourclip
