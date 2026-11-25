#include "ThirdPartyNotices.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

// Vem do CMake (fourclip_third_party_notices_name_for, cmake/ThirdPartyNotices.cmake): o nome do
// arquivo tem uma fonte só, a mesma que põe o arquivo no pacote.
#ifndef FOURCLIP_THIRD_PARTY_NOTICES_NAME
#error "FOURCLIP_THIRD_PARTY_NOTICES_NAME não definido: chame fourclip_third_party_notices_name_for no CMake"
#endif

namespace fourclip {

ThirdPartyNotices::ThirdPartyNotices(QObject *parent)
    : ThirdPartyNotices(QCoreApplication::applicationDirPath(), parent)
{
}

ThirdPartyNotices::ThirdPartyNotices(const QString &applicationDir, QObject *parent)
    : QObject(parent)
{
    const QString path = locate(applicationDir);
    if (!path.isEmpty())
        m_url = QUrl::fromLocalFile(path);
}

QString ThirdPartyNotices::fileName()
{
    return QStringLiteral(FOURCLIP_THIRD_PARTY_NOTICES_NAME);
}

QString ThirdPartyNotices::locate(const QString &applicationDir)
{
    const QDir dir(applicationDir);
    const QStringList candidates{dir.filePath(QStringLiteral("../Resources/") + fileName()),
                                 dir.filePath(fileName())};
    for (const QString &candidate : candidates) {
        const QFileInfo info(candidate);
        if (info.isFile())
            return info.canonicalFilePath();
    }
    return {};
}

} // namespace fourclip
