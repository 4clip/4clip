#include "DriveAuth.h"

#include "CloudClock.h"
#include "Logging.h"
#include "SecretStore.h"

#include <QDesktopServices>
#include <QHostAddress>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QOAuthHttpServerReplyHandler>
#include <QUrlQuery>

#include <utility>

namespace fourclip {

namespace {

const QString LoopbackHost = QStringLiteral("127.0.0.1");
const QString InvalidGrant = QStringLiteral("invalid_grant");

AccessToken tokenFailure(CloudResult::Status status, const CloudMessage &error)
{
    return {{}, status, error};
}

CloudMessage message(const char *text)
{
    return CloudMessage::of("DriveAuth", text);
}

} // namespace

DriveAuth::DriveAuth(const Dependencies &dependencies, QObject *parent)
    : QObject(parent)
    , m_clock(dependencies.clock)
    , m_secrets(dependencies.secrets)
    , m_network(dependencies.network)
    , m_app(dependencies.app)
    , m_revokeUrl(dependencies.endpoints.revoke)
    , m_openBrowser(dependencies.openBrowser)
    , m_flow(dependencies.network)
{
    if (!m_openBrowser)
        m_openBrowser = [](const QUrl &url) { QDesktopServices::openUrl(url); };
    m_refreshToken = m_secrets->read(refreshTokenKey());
    setUpFlow(dependencies.endpoints);
}

DriveAuth::~DriveAuth()
{
    // O fluxo ainda pode responder aos pedidos em andamento enquanto é destruído.
    m_flow.disconnect(this);
}

void DriveAuth::setUpFlow(const GoogleEndpoints &endpoints)
{
    m_flow.setClientIdentifier(m_app.clientId);
    m_flow.setClientIdentifierSharedKey(m_app.clientSecret);
    m_flow.setAuthorizationUrl(endpoints.authorization);
    m_flow.setTokenUrl(endpoints.token);
    m_flow.setRequestedScopeTokens({scope()});
    m_flow.setPkceMethod(QOAuth2AuthorizationCodeFlow::PkceMethod::S256);
    m_flow.setAutoRefresh(false); // renova sob demanda, quando um pedido precisa
    m_flow.setReplyHandler(&m_tokenReplies);
    m_flow.setModifyParametersFunction([](QAbstractOAuth::Stage stage, QMultiMap<QString, QVariant> *parameters) {
        // O Google só entrega o refresh token com acesso offline.
        if (stage == QAbstractOAuth::Stage::RequestingAuthorization)
            parameters->replace(QStringLiteral("access_type"), QStringLiteral("offline"));
    });
    m_flow.setNetworkRequestModifier(this, [](QNetworkRequest &request, QAbstractOAuth::Stage) {
        request.setTransferTimeout(TokenRequestTimeoutMs);
    });
    connectFlow();
}

void DriveAuth::connectFlow()
{
    connect(&m_flow, &QAbstractOAuth::authorizeWithBrowser, this, [this](const QUrl &url) { m_openBrowser(url); });
    connect(&m_flow, &QAbstractOAuth::granted, this, &DriveAuth::onGranted);
    connect(&m_flow, &QAbstractOAuth::requestFailed, this, &DriveAuth::onRequestFailed);
    connect(&m_flow, &QAbstractOAuth2::serverReportedErrorOccurred, this,
        [this](const QString &error, const QString &description, const QUrl &) { onServerError(error, description); });
}

CloudMessage DriveAuth::problem() const
{
    if (!isAvailable())
        return m_app.problem();
    if (!isConnected())
        return message(QT_TRANSLATE_NOOP("DriveAuth", "Conecte a conta do Google para enviar ao Google Drive."));
    return {};
}

void DriveAuth::connectAccount()
{
    if (!isAvailable())
        return emit connectFailed(m_app.problem().text());
    if (isConnecting())
        return;
    if (!openLoopback())
        return emit connectFailed(tr("Não foi possível abrir a porta local para a resposta do Google."));
    setMode(Mode::Connecting);
    const quint64 attempt = ++m_connectAttempt;
    m_clock->schedule(ConnectTimeoutMs, this, [this, attempt] {
        if (isConnecting() && attempt == m_connectAttempt)
            cancelConnect();
    });
    qCInfo(lcCloud) << "Google: esperando a autorização no navegador, retorno em" << m_loopback->callback();
    m_flow.grant();
}

bool DriveAuth::openLoopback()
{
    auto *loopback = new QOAuthHttpServerReplyHandler(QHostAddress::LocalHost, 0, this);
    if (!loopback->isListening()) {
        delete loopback;
        return false;
    }
    loopback->setCallbackHost(LoopbackHost);
    loopback->setCallbackText(tr("Conta conectada. Pode fechar esta janela e voltar ao 4clip."));
    m_loopback = loopback;
    m_flow.setReplyHandler(loopback);
    return true;
}

void DriveAuth::cancelConnect()
{
    if (!isConnecting())
        return;
    endConnect();
    emit connectFailed(tr("A conexão com o Google não terminou."));
}

void DriveAuth::endConnect()
{
    m_flow.setReplyHandler(&m_tokenReplies);
    if (m_loopback) {
        m_loopback->close();
        m_loopback->deleteLater();
    }
    setMode(Mode::Idle);
}

void DriveAuth::setMode(Mode mode)
{
    const bool wasConnecting = isConnecting();
    m_mode = mode;
    if (wasConnecting != isConnecting())
        emit connectingChanged();
}

void DriveAuth::onGranted()
{
    // A renovação que falha também volta o fluxo para "Granted", com o token antigo: quem
    // responde nesse caso é o tratamento do erro.
    if (m_mode == Mode::Refreshing && m_flow.token() == m_tokenBeforeRefresh)
        return;
    const QDateTime expiration = m_flow.expirationAt();
    const qint64 lifetimeMs = expiration.isValid() ? QDateTime::currentDateTimeUtc().msecsTo(expiration) : DefaultLifetimeMs;
    m_expiresAtMs = m_clock->monotonicMs() + lifetimeMs;
    const bool connecting = isConnecting();
    if (connecting)
        endConnect();
    setMode(Mode::Idle);
    keepRefreshToken();
    if (connecting)
        qCInfo(lcCloud) << "Google: conta conectada";
    answerWaiting({m_flow.token(), CloudResult::Status::Ok, {}});
}

void DriveAuth::keepRefreshToken()
{
    // Na renovação o Google costuma não mandar outro refresh token: o que já existe continua.
    const QString received = m_flow.refreshToken();
    if (received.isEmpty() || received == m_refreshToken)
        return;
    const bool wasConnected = isConnected();
    m_refreshToken = received;
    if (!m_secrets->write(refreshTokenKey(), received))
        qCWarning(lcCloud) << "Google: o cofre recusou o refresh token";
    if (!wasConnected)
        emit connectedChanged();
}

void DriveAuth::onRequestFailed()
{
    // Depois do serverReportedErrorOccurred que pode vir junto (ele diz se o acesso foi revogado).
    QMetaObject::invokeMethod(this, &DriveAuth::endFailedRequest, Qt::QueuedConnection);
}

void DriveAuth::endFailedRequest()
{
    if (isConnecting()) {
        endConnect();
        return emit connectFailed(tr("O Google não concluiu a conexão. Tente de novo."));
    }
    if (m_mode != Mode::Refreshing)
        return;
    setMode(Mode::Idle);
    answerWaiting(tokenFailure(CloudResult::Status::Retry,
        message(QT_TRANSLATE_NOOP("DriveAuth", "Não foi possível renovar o acesso ao Google."))));
}

void DriveAuth::onServerError(const QString &error, const QString &description)
{
    qCWarning(lcCloud) << "Google: erro" << error << description;
    if (isConnecting()) {
        endConnect();
        return emit connectFailed(tr("O Google recusou a conexão: %1").arg(description.isEmpty() ? error : description));
    }
    if (error != InvalidGrant || !isConnected())
        return;
    // O acesso foi revogado (ou o refresh token venceu): só conectando de novo.
    setMode(Mode::Idle);
    forgetAccount();
    answerWaiting(tokenFailure(CloudResult::Status::Failed,
        message(QT_TRANSLATE_NOOP("DriveAuth", "O Google não aceita mais o acesso do 4clip. Conecte a conta de novo."))));
}

void DriveAuth::disconnectAccount()
{
    cancelConnect();
    const QString refreshToken = m_refreshToken;
    forgetAccount();
    if (!refreshToken.isEmpty())
        revoke(refreshToken);
    answerWaiting(tokenFailure(CloudResult::Status::Failed, problem()));
}

void DriveAuth::forgetAccount()
{
    const bool wasConnected = isConnected();
    m_refreshToken.clear();
    m_expiresAtMs = 0;
    m_flow.setToken({});
    m_flow.setRefreshToken({});
    m_secrets->remove(refreshTokenKey());
    if (wasConnected)
        emit connectedChanged();
}

void DriveAuth::revoke(const QString &refreshToken)
{
    QNetworkRequest request(m_revokeUrl);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QByteArrayLiteral("application/x-www-form-urlencoded"));
    request.setTransferTimeout(TokenRequestTimeoutMs);
    QUrlQuery body;
    body.addQueryItem(QStringLiteral("token"), refreshToken);
    QNetworkReply *reply = m_network->post(request, body.toString(QUrl::FullyEncoded).toUtf8());
    connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
}

void DriveAuth::accessToken(Done done)
{
    if (!problem().isEmpty())
        return later(std::move(done), tokenFailure(CloudResult::Status::Failed, problem()));
    if (hasValidToken())
        return later(std::move(done), {m_flow.token(), CloudResult::Status::Ok, {}});
    m_waiting.append(std::move(done));
    if (m_mode != Mode::Idle)
        return;
    setMode(Mode::Refreshing);
    m_tokenBeforeRefresh = m_flow.token();
    m_flow.setRefreshToken(m_refreshToken);
    m_flow.refreshTokens();
    const quint64 refresh = ++m_refreshAttempt;
    m_clock->schedule(RefreshTimeoutMs, this, [this, refresh] {
        if (m_mode == Mode::Refreshing && refresh == m_refreshAttempt)
            endFailedRequest();
    });
}

bool DriveAuth::hasValidToken() const
{
    return !m_flow.token().isEmpty() && m_clock->monotonicMs() + RefreshLeadMs < m_expiresAtMs;
}

void DriveAuth::answerWaiting(const AccessToken &token)
{
    const QList<Done> waiting = std::exchange(m_waiting, {});
    for (const Done &done : waiting)
        done(token);
}

void DriveAuth::later(Done done, const AccessToken &token)
{
    QMetaObject::invokeMethod(this, [done = std::move(done), token] { done(token); }, Qt::QueuedConnection);
}

} // namespace fourclip
