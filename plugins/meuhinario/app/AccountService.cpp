#include "AccountService.h"

#include "PluginHost.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QLocale>
#include <QSysInfo>
#include <QUrl>

#include <utility>

namespace fourclip::meuhinario {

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
    , m_openUrl([](const QUrl &url) { return QDesktopServices::openUrl(url); })
    , m_sync(client, store)
{
    m_client->setToken(m_host->readSecret(TokenKey));
    connect(&m_login, &DeviceLogin::codeChanged, this, &AccountService::onCodeChanged);
    connect(&m_login, &DeviceLogin::approved, this, &AccountService::onApproved);
    connect(&m_sync, &LibrarySync::runningChanged, this, &AccountService::syncChanged);
    connect(&m_sync, &LibrarySync::finished, this, &AccountService::onSyncFinished);
    connect(&m_sync, &LibrarySync::failed, this, &AccountService::onSyncFailed);
    connect(&m_sync, &LibrarySync::sessionExpired, this, &AccountService::onSessionExpired);
    connect(m_client, &MeuHinarioClient::sessionExpired, this, &AccountService::onSessionExpired);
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

QString AccountService::notice() const
{
    if (m_sessionExpired)
        return tr("O acesso deste computador ao Meu Hinário expirou ou foi desconectado. Os hinos e as configurações guardados continuam aqui; entre de novo para sincronizar.");
    if (!m_logoutUnanswered)
        return {};
    return tr("Você saiu da conta neste computador, mas o Meu Hinário não respondeu. O acesso deste computador continua valendo na conta. Para revogar, entre no site do Meu Hinário em Minha conta › Dispositivos conectados.");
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
                                  // Descrição do Meu Hinário (o "title" da API): separa hinários de mesmo nome.
                                  {QStringLiteral("description"), hymnal.title.trimmed()},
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
        if (setting.removed)
            continue; // cópia local de quem já a usava; não se escolhe de novo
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
    m_login.start(tr("4clip · %1").arg(QSysInfo::machineHostName()));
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
        m_openUrl(QUrl(url));
}

// Código novo: o navegador abre sozinho. Código apagado (cancelar, recomeçar) não abre nada.
void AccountService::onCodeChanged()
{
    if (!m_login.userCode().isEmpty())
        openVerificationPage();
}

void AccountService::logout()
{
    // O client manda o DELETE com o token atual e já o esquece; a resposta só decide o aviso.
    m_client->logout(this, [this](const ApiResult<NoContent> &result) { onLoggedOut(result.error); });
    forgetSession();
}

void AccountService::onLoggedOut(ApiError error)
{
    // 401: o token já não valia (revogado ou expirado), então não há o que avisar. Se alguém
    // entrou de novo antes da resposta, o aviso seria sobre uma sessão que já não existe.
    const bool unanswered = error != ApiError::None && error != ApiError::SessionExpired;
    if (!unanswered || signedIn() || m_logoutUnanswered)
        return;
    m_logoutUnanswered = true;
    emit accountChanged();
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
    m_openUrl(AccountPage);
}

void AccountService::onApproved(const DeviceGrant &grant)
{
    // Outra conta depois de uma sessão expirada: os hinos da anterior não ficam neste computador.
    const std::optional<Account> previous = m_store->account();
    if (previous && previous->id != grant.user.id) {
        m_store->clear();
        emit libraryChanged();
    }
    m_host->writeSecret(TokenKey, grant.token);
    m_client->setToken(grant.token);
    m_logoutUnanswered = false;
    m_sessionExpired = false;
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

// Só o token: o que está no ar e o cache continuam (sem conta, o 4clip usa o que está guardado).
void AccountService::forgetToken()
{
    m_login.cancel();
    m_sync.cancel(); // uma resposta em voo não pode regravar o cache
    m_host->removeSecret(TokenKey);
    m_client->setToken({});
    m_lastSync = {};
}

// Sair (pedido do operador): token e cache somem.
void AccountService::forgetSession()
{
    forgetToken();
    m_sessionExpired = false;
    m_store->clear();
    emit accountChanged();
    emit libraryChanged();
}

// 401 (token vencido ou desconectado na conta), que pode chegar pela sincronização automática no
// meio do evento: sai da conta, mas o hino no ar, a fila e as configurações não mudam.
void AccountService::onSessionExpired()
{
    if (!signedIn())
        return;
    forgetToken();
    m_sessionExpired = true;
    emit accountChanged();
    emit syncChanged();
}

} // namespace fourclip::meuhinario
