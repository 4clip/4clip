#include "GoogleAccountController.h"

#include "DriveAuth.h"

namespace fourclip {

GoogleAccountController::GoogleAccountController(DriveAuth *auth, DriveFolders *folders, QObject *parent)
    : QObject(parent)
    , m_auth(auth)
    , m_drive(folders)
{
    connect(auth, &DriveAuth::connectedChanged, this, &GoogleAccountController::connectedChanged);
    connect(auth, &DriveAuth::connectingChanged, this, &GoogleAccountController::connectingChanged);
    connect(auth, &DriveAuth::connectFailed, this, &GoogleAccountController::failed);
    connect(auth, &DriveAuth::connectedChanged, this, [this] {
        if (!connected())
            setFolders({});
    });
}

bool GoogleAccountController::available() const
{
    return m_auth->isAvailable();
}

QString GoogleAccountController::unavailableReason() const
{
    return available() ? QString() : m_auth->problem().text();
}

bool GoogleAccountController::connected() const
{
    return m_auth->isConnected();
}

bool GoogleAccountController::connecting() const
{
    return m_auth->isConnecting();
}

QVariantList GoogleAccountController::folders() const
{
    QVariantList list;
    for (const DriveFolder &folder : m_folders)
        list.append(QVariantMap {{QStringLiteral("id"), folder.id}, {QStringLiteral("name"), folder.name}});
    return list;
}

void GoogleAccountController::connectAccount()
{
    m_auth->connectAccount();
}

void GoogleAccountController::cancelConnect()
{
    m_auth->cancelConnect();
}

void GoogleAccountController::disconnectAccount()
{
    m_auth->disconnectAccount();
}

void GoogleAccountController::refreshFolders()
{
    if (!connected() || m_loadingFolders)
        return;
    setLoadingFolders(true);
    m_drive->list([this, guard = QPointer(this)](const QList<DriveFolder> &folders, const CloudResult &result) {
        if (!guard)
            return;
        setLoadingFolders(false);
        if (!result.ok())
            return emit failed(result.error.text());
        setFolders(folders);
    });
}

void GoogleAccountController::createFolder(const QString &name)
{
    const QString trimmed = name.trimmed();
    if (!connected() || trimmed.isEmpty())
        return;
    m_drive->create(trimmed, [this, guard = QPointer(this)](const DriveFolder &folder, const CloudResult &result) {
        if (!guard)
            return;
        if (!result.ok())
            return emit failed(result.error.text());
        QList<DriveFolder> folders = m_folders;
        folders.append(folder);
        setFolders(folders);
        emit folderCreated(folder.id, folder.name);
    });
}

void GoogleAccountController::setFolders(const QList<DriveFolder> &folders)
{
    if (folders == m_folders)
        return;
    m_folders = folders;
    emit foldersChanged();
}

void GoogleAccountController::setLoadingFolders(bool loading)
{
    if (loading == m_loadingFolders)
        return;
    m_loadingFolders = loading;
    emit loadingFoldersChanged();
}

} // namespace fourclip
