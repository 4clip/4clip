#include "DriveConfig.h"

namespace take {

namespace {

const QString FolderIdKey = QStringLiteral("folderId");
const QString FolderNameKey = QStringLiteral("folderName");

} // namespace

QString DriveConfig::problem() const
{
    if (folderId.isEmpty())
        return tr("Escolha a pasta do Google Drive.");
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

} // namespace take
