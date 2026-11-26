#pragma once

#include "DeviceLogin.h"
#include "LibraryStore.h"
#include "LibrarySync.h"
#include "MeuHinarioClient.h"

#include <QObject>
#include <QVariantList>

#include <functional>
#include <utility>

class QUrl;

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::meuhinario {

// Conta do Meu Hinário no 4clip: login por código, token no cofre do sistema, sincronização e
// o que a página de configurações mostra (hinários offline, configurações de apresentação).
class AccountService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool signedIn READ signedIn NOTIFY accountChanged)
    Q_PROPERTY(QString userName READ userName NOTIFY accountChanged)
    Q_PROPERTY(QString userEmail READ userEmail NOTIFY accountChanged)
    // Aviso da conta: saiu sem resposta do servidor (o token pode continuar valendo na conta) ou
    // a sessão expirou/foi desconectada (os hinos guardados ficam). Vazio sem aviso.
    Q_PROPERTY(QString notice READ notice NOTIFY accountChanged)
    Q_PROPERTY(QObject *login READ login CONSTANT)
    Q_PROPERTY(bool syncing READ syncing NOTIFY syncChanged)
    Q_PROPERTY(bool online READ online NOTIFY syncChanged)
    Q_PROPERTY(QString syncText READ syncText NOTIFY syncChanged)
    // [{id, name, count, personal, offline}]
    Q_PROPERTY(QVariantList hymnals READ hymnals NOTIFY libraryChanged)
    // [{id, name, isDefault, lowerThird, linesPerSlide}]
    Q_PROPERTY(QVariantList settings READ settings NOTIFY libraryChanged)
    Q_PROPERTY(QString diskUsage READ diskUsage NOTIFY libraryChanged)

public:
    using UrlOpener = std::function<bool(const QUrl &)>;

    AccountService(plugin::PluginHost *host, MeuHinarioClient *client, LibraryStore *store, QObject *parent = nullptr);

    // Quem abre o navegador. Os testes trocam para não abrir o navegador de verdade.
    void setUrlOpener(UrlOpener opener) { m_openUrl = std::move(opener); }

    bool signedIn() const { return m_client->hasToken(); }
    QString userName() const;
    QString userEmail() const;
    QString notice() const;
    QObject *login() { return &m_login; }
    bool syncing() const { return m_sync.isRunning(); }
    bool online() const { return m_online; }
    QString syncText() const;
    QVariantList hymnals() const;
    QVariantList settings() const;
    QString diskUsage() const;

    // Pede um código e, quando ele chega, abre o navegador na página de autorização com o código
    // já preenchido. O código continua na tela, para conferir ou digitar em outro aparelho.
    Q_INVOKABLE void startLogin();
    Q_INVOKABLE void cancelLogin();
    // Abre de novo a página de autorização (a aba foi fechada, outro navegador).
    Q_INVOKABLE void openVerificationPage();
    Q_INVOKABLE void logout();
    Q_INVOKABLE void sync();
    Q_INVOKABLE void toggleOffline(int hymnalId);
    Q_INVOKABLE void openAccountPage();

signals:
    void accountChanged();
    void syncChanged();
    // Configurações ou hinos novos no cache: as telas no ar podem ser redesenhadas.
    void libraryChanged();

private:
    void onCodeChanged();
    void onApproved(const DeviceGrant &grant);
    void onSyncFinished();
    void onSyncFailed(const QString &reason);
    void forgetToken();
    void forgetSession();
    void onSessionExpired();
    void onLoggedOut(ApiError error);

    plugin::PluginHost *m_host = nullptr;
    MeuHinarioClient *m_client = nullptr;
    LibraryStore *m_store = nullptr;
    DeviceLogin m_login;
    UrlOpener m_openUrl;
    LibrarySync m_sync;
    bool m_online = true;
    QDateTime m_lastSync;
    QString m_syncError;
    bool m_logoutUnanswered = false; // o DELETE do token não chegou ao servidor (ou falhou lá)
    bool m_sessionExpired = false;   // 401 sem o operador pedir: sai da conta, o cache fica
};

} // namespace fourclip::meuhinario
