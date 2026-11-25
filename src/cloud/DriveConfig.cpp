#include "DriveConfig.h"

namespace fourclip {

namespace {

const QString FolderIdKey = QStringLiteral("folderId");
const QString FolderNameKey = QStringLiteral("folderName");

} // namespace

CloudMessage DriveConfig::problem() const
{
    if (folderId.isEmpty())
        return CloudMessage::of("DriveConfig", QT_TRANSLATE_NOOP("DriveConfig", "Escolha a pasta do Google Drive."));
    return {};
}

QVariantMap DriveConfig::toMap() const
{
    return {{FolderIdKey, folderId}, {FolderNameKey, folderName}};
}

DriveConfig DriveConfig::fromMap(const QVariantMap &map)
{
    return {map.value(FolderIdKey).toString(), map.value(FolderNameKey).toString()};
}

} // namespace fourclip
