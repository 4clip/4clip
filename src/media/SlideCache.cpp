#include "SlideCache.h"

#include "SlidePageFolder.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QFileInfo>
#include <QStandardPaths>

namespace fourclip {
namespace SlideCache {

namespace {

QString keyOf(const QString &original)
{
    const QFileInfo info(original);
    const QByteArray key = QStringLiteral("%1|%2|%3")
                               .arg(info.absoluteFilePath(), info.lastModified().toString(Qt::ISODateWithMs))
                               .arg(info.size())
                               .toUtf8();
    return QString::fromLatin1(QCryptographicHash::hash(key, QCryptographicHash::Sha1).toHex());
}

QString cacheFolder(const QString &name)
{
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QLatin1Char('/') + name;
}

} // namespace

QString pdfFor(const QString &original)
{
    return cacheFolder(QStringLiteral("slides-pdf/")) + keyOf(original) + QStringLiteral(".pdf");
}

QString pagesFolderFor(const QString &original)
{
    return cacheFolder(QStringLiteral("slides-images/")) + keyOf(original);
}

bool isReady(const QString &original)
{
    if (!QFileInfo::exists(original))
        return false;
    return QFileInfo(pdfFor(original)).size() > 0 || !SlidePageFolder::pages(pagesFolderFor(original)).isEmpty();
}

} // namespace SlideCache
} // namespace fourclip
