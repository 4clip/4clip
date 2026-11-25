#pragma once

#include "AccessTokenSource.h"
#include "GoogleApp.h"

#include <QList>
#include <QOAuth2AuthorizationCodeFlow>
#include <QOAuthOobReplyHandler>
#include <QObject>
#include <QPointer>

class QNetworkAccessManager;
class QOAuthHttpServerReplyHandler;

namespace fourclip {

class CloudClock;
class SecretStore;

// Conta do Google do envio para o Drive: OAuth 2.0 de app desktop com PKCE (S256) e retorno
// para 127.0.0.1 numa porta livre (Qt NetworkAuth). Escopo mínimo drive.file: o 4clip só vê o
// que ele mesmo criou. O refresh token fica no SecretStore; o access token só na memória,
// renovado quando vence (ou quando o Drive o recusa).
class DriveAuth : public QObject, public AccessTokenSource
{
    Q_OBJECT

public:
    // Sem resposta do navegador nesse tempo, a porta local fecha.
    static constexpr qint64 ConnectTimeoutMs = 10 * 60 * 1000;
    // Renova um pouco antes de vencer, para o pedido não chegar com token vencido.
    static constexpr qint64 RefreshLeadMs = 60 * 1000;
    static constexpr qint64 DefaultLifetimeMs = 60 * 60 * 1000;
    static constexpr int TokenRequestTimeoutMs = 30000;
    // Sem resposta nenhuma do fluxo (nem erro), a renovação desiste e o envio tenta mais tarde.
    static constexpr qint64 RefreshTimeoutMs = 2 * TokenRequestTimeoutMs;

    static QString refreshTokenKey() { return QStringLiteral("cloud/google/refresh"); }
    static QByteArray scope() { return QByteArrayLiteral("https://www.googleapis.com/auth/drive.file"); }

    using OpenBrowser = std::function<void(const QUrl &)>;

    struct Dependencies
    {
        SecretStore *secrets = nullptr;
        QNetworkAccessManager *network = nullptr;
        CloudClock *clock = nullptr;
        GoogleAppCredentials app;
        GoogleEndpoints endpoints;
        OpenBrowser openBrowser; // vazio: QDesktopServices::openUrl
    };

    explicit DriveAuth(const Dependencies &dependencies, QObject *parent = nullptr);
    ~DriveAuth() override;

    bool isAvailable() const { return m_app.isConfigured(); }
    bool isConnected() const { return !m_refreshToken.isEmpty(); }
    bool isConnecting() const { return m_mode == Mode::Connecting; }

    // Abre o navegador na tela de consentimento do Google; a resposta chega por connectedChanged
    // ou connectFailed.
    void connectAccount();
    void cancelConnect();
    // Esquece a conta neste computador (e pede ao Google para revogar o acesso).
    void disconnectAccount();

    CloudMessage problem() const override;
    void accessToken(Done done) override;
    void invalidateAccessToken() override { m_expiresAtMs = 0; }

signals:
    void connectedChanged();
    void connectingChanged();
    void connectFailed(const QString &message);

private:
    enum class Mode { Idle, Connecting, Refreshing };

    void setUpFlow(const GoogleEndpoints &endpoints);
    void connectFlow();
    bool openLoopback();
    void endConnect();
    void setMode(Mode mode);
    void onGranted();
    void onRequestFailed();
    void endFailedRequest();
    void onServerError(const QString &error, const QString &description);
    void keepRefreshToken();
    void forgetAccount();
    void revoke(const QString &refreshToken);
    bool hasValidToken() const;
    void answerWaiting(const AccessToken &token);
    void later(Done done, const AccessToken &token);

    CloudClock *m_clock = nullptr;
    SecretStore *m_secrets = nullptr;
    QNetworkAccessManager *m_network = nullptr;
    GoogleAppCredentials m_app;
    QUrl m_revokeUrl;
    OpenBrowser m_openBrowser;
    QOAuth2AuthorizationCodeFlow m_flow;
    QOAuthOobReplyHandler m_tokenReplies;
    QPointer<QOAuthHttpServerReplyHandler> m_loopback;
    Mode m_mode = Mode::Idle;
    quint64 m_connectAttempt = 0;
    quint64 m_refreshAttempt = 0;
    QString m_tokenBeforeRefresh;
    QString m_refreshToken;
    qint64 m_expiresAtMs = 0;
    QList<Done> m_waiting;
};

} // namespace fourclip
