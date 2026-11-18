#include "AccountService.h"

#include "PluginHost.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QLocale>
#include <QSysInfo>
#include <QUrl>

namespace take::meuhinario {

namespace {

const QString TokenKey = QStringLiteral("token");
const QUrl AccountPage(QStringLiteral("https://meuhinario.com.br/conta"));

} // namespace

AccountService::AccountService(plugin::PluginHost *host, MeuHinarioClient *client, LibraryStore *store, QObject *parent)
    : QObject(parent)
    , m_host(host)
    , m_client(client)
    , m_store(store)
    , m_login(client)
    , m_sync(client, store)
{
    m_client->setToken(m_host->readSecret(TokenKey));
    connect(&m_login, &DeviceLogin::approved, this, &AccountService::onApproved);
    connect(&m_sync, &LibrarySync::runningChanged, this, &AccountService::syncChanged);
    connect(&m_sync, &LibrarySync::finished, this, &AccountService::onSyncFinished);
    connect(&m_sync, &LibrarySync::failed, this, &AccountService::onSyncFailed);
    connect(&m_sync, &LibrarySync::sessionExpired, this, &AccountService::forgetSession);
    connect(m_client, &MeuHinarioClient::sessionExpired, this, &AccountService::forgetSession);
}

QString AccountService::userName() const
{
    const auto account = m_store->account();
    return account ? account->name : QString();
}

QString AccountService::userEmail() const
{
    const auto account = m_store->account();
    return account ? account->email : QString();
}

QString AccountService::syncText() const
{
    if (m_sync.isRunning())
        return tr("Sincronizando…");
    if (!m_syncError.isEmpty())
        return m_syncError;
    if (!m_lastSync.isValid())
        return tr("Ainda não sincronizado neste computador");
    return tr("Sincronizado às %1").arg(QLocale().toString(m_lastSync.time(), QLocale::ShortFormat));
}

QVariantList AccountService::hymnals() const
{
    QVariantList result;
    for (const Hymnal &hymnal : m_store->hymnals()) {
        result.append(QVariantMap{{QStringLiteral("id"), hymnal.id},
                                  {QStringLiteral("name"), hymnal.name},
                                  {QStringLiteral("count"), hymnal.hymnCount},
                                  {QStringLiteral("personal"), hymnal.personal},
                                  {QStringLiteral("offline"), m_store->isOffline(hymnal.id)}});
    }
    return result;
}

QVariantList AccountService::settings() const
{
    QVariantList result;
    for (const PresentationSetting &setting : m_store->settings()) {
        result.append(QVariantMap{{QStringLiteral("id"), setting.id},
                                  {QStringLiteral("name"), setting.name},
                                  {QStringLiteral("isDefault"), setting.isDefault},
                                  {QStringLiteral("lowerThird"), setting.style == PresentationSetting::Style::LowerThird},
                                  {QStringLiteral("linesPerSlide"), setting.linesPerSlide}});
    }
    return result;
}

QString AccountService::diskUsage() const
{
    return QLocale().formattedDataSize(m_store->diskUsageBytes());
}

void AccountService::startLogin()
{
    m_login.start(tr("Take · %1").arg(QSysInfo::machineHostName()));
}

void AccountService::cancelLogin()
{
    m_login.cancel();
}

void AccountService::openVerificationPage()
{
    const QString url = m_login.verificationUriComplete().isEmpty() ? m_login.verificationUri()
                                                                    : m_login.verificationUriComplete();
    if (!url.isEmpty())
        QDesktopServices::openUrl(QUrl(url));
}

void AccountService::logout()
{
    m_client->logout(this, [](const ApiResult<NoContent> &) {});
    forgetSession();
}

void AccountService::sync()
{
    if (signedIn())
        m_sync.start();
}

void AccountService::toggleOffline(int hymnalId)
{
    m_store->setOffline(hymnalId, !m_store->isOffline(hymnalId));
    emit libraryChanged();
    sync(); // baixa (ou descarta) o pacote agora
}

void AccountService::openAccountPage()
{
    QDesktopServices::openUrl(AccountPage);
}

void AccountService::onApproved(const DeviceGrant &grant)
{
    m_host->writeSecret(TokenKey, grant.token);
    m_client->setToken(grant.token);
    m_store->saveAccount(grant.user);
    emit accountChanged();
    sync();
}

void AccountService::onSyncFinished()
{
    m_online = true;
    m_syncError.clear();
    m_lastSync = QDateTime::currentDateTime();
    emit syncChanged();
    emit libraryChanged();
}

void AccountService::onSyncFailed(const QString &reason)
{
    m_online = false;
    m_syncError = tr("Sem conexão com o Meu Hinário: usando o que está guardado (%1)").arg(reason);
    emit syncChanged();
    emit libraryChanged();
}

void AccountService::forgetSession()
{
    m_login.cancel();
    m_host->removeSecret(TokenKey);
    m_client->setToken({});
    m_store->clear();
    m_lastSync = {};
    emit accountChanged();
    emit libraryChanged();
}

} // namespace take::meuhinario
