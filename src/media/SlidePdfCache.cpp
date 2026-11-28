#include "SlidePdfCache.h"

#include "SlideFiles.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QFileInfo>
#include <QStandardPaths>

namespace fourclip {
namespace SlidePdfCache {

QString pdfFor(const QString &original)
{
    const QFileInfo info(original);
    const QByteArray key = QStringLiteral("%1|%2|%3")
                               .arg(info.absoluteFilePath(), info.lastModified().toString(Qt::ISODateWithMs))
                               .arg(info.size())
                               .toUtf8();
    const QString hash = QString::fromLatin1(QCryptographicHash::hash(key, QCryptographicHash::Sha1).toHex());
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/slides-pdf/") + hash
        + QStringLiteral(".pdf");
}

bool isReady(const QString &original)
{
    return QFileInfo::exists(original) && QFileInfo(pdfFor(original)).size() > 0;
}

QString resolve(const QString &file)
{
    if (SlideFiles::isPdf(file))
        return file;
    return SlideFiles::isPresentation(file) && isReady(file) ? pdfFor(file) : QString();
}

} // namespace SlidePdfCache
} // namespace fourclip
