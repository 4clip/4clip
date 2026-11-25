#include "MediaItem.h"

#include <QFileInfo>
#include <QSet>
#include <QVariantMap>

namespace fourclip {

namespace {

const QSet<QString> ImageExtensions{QStringLiteral("png"), QStringLiteral("jpg"),  QStringLiteral("jpeg"),
                                    QStringLiteral("gif"), QStringLiteral("bmp"),  QStringLiteral("webp"),
                                    QStringLiteral("tga"), QStringLiteral("psd")};
const QSet<QString> VideoExtensions{QStringLiteral("mp4"), QStringLiteral("mov"), QStringLiteral("mkv"),
                                    QStringLiteral("avi"), QStringLiteral("webm"), QStringLiteral("m4v"),
                                    QStringLiteral("ts"),  QStringLiteral("flv")};
const QSet<QString> AudioExtensions{QStringLiteral("mp3"), QStringLiteral("wav"), QStringLiteral("aac"),
                                    QStringLiteral("m4a"), QStringLiteral("flac"), QStringLiteral("ogg"),
                                    QStringLiteral("opus")};

const QString FileKey = QStringLiteral("file");
const QString SecondsKey = QStringLiteral("seconds");

} // namespace

bool MediaItem::typeOf(const QString &file, Type *type)
{
    const QString extension = QFileInfo(file).suffix().toLower();
    if (ImageExtensions.contains(extension))
        *type = Type::Image;
    else if (VideoExtensions.contains(extension))
        *type = Type::Video;
    else if (AudioExtensions.contains(extension))
        *type = Type::Audio;
    else
        return false;
    return true;
}

QList<MediaItem> MediaItem::fromSettings(const QVariantList &items)
{
    QList<MediaItem> result;
    for (const QVariant &value : items) {
        const QVariantMap map = value.toMap();
        MediaItem item;
        item.file = map.value(FileKey).toString();
        if (!typeOf(item.file, &item.type))
            continue; // extensão desconhecida: ignorada, a validação avisa o operador
        item.imageSeconds = map.value(SecondsKey, DefaultImageSeconds).toDouble();
        result.append(item);
    }
    return result;
}

QVariantList MediaItem::toSettings(const QList<MediaItem> &items)
{
    QVariantList result;
    for (const MediaItem &item : items)
        result.append(QVariantMap{{FileKey, item.file}, {SecondsKey, item.imageSeconds}});
    return result;
}

} // namespace fourclip
