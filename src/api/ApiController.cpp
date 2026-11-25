#include "ApiController.h"

#include "ApiClientModel.h"
#include "ApiPairing.h"
#include "ApiSnapshots.h"
#include "ApiState.h"
#include "ApiTokenRegistry.h"
#include "HttpApiServer.h"
#include "Logging.h"
#include "ObsWebSocketServer.h"
#include "WebSocketApiServer.h"

#include <QNetworkInterface>
#include <QSettings>

namespace fourclip {

namespace {

const QString SettingsGroup = QStringLiteral("api");

} // namespace

ApiController::ApiController(Parts parts, QObject *parent)
    : QObject(parent)
    , m_settings(parts.settings)
    , m_config(load(parts.settings))
    , m_token(parts.secrets)
    , m_functions(parts.targets)
    , m_state(new ApiState(parts.targets, this))
    , m_protocol(&m_functions, m_state)
    , m_clients(new ApiClientModel(this))
    , m_tokens(new ApiTokenRegistry({&m_token, parts.settings, parts.secrets, {}}, this))
    , m_pairing(new ApiPairing({m_tokens, {}}, this))
    , m_snapshots(parts.thumbnails ? new ApiSnapshots({parts.thumbnails, parts.targets.inputs, {}}, this) : nullptr)
    , m_webSocket(new WebSocketApiServer({&m_protocol, m_state, m_tokens, m_pairing, &m_clientIds}, this))
    , m_http(new HttpApiServer({&m_functions, m_state, m_tokens, m_snapshots}, this))
    , m_obsWebSocket(new ObsWebSocketServer(
          {&m_functions, m_state, m_tokens, parts.targets, parts.audio, parts.stats, &m_clientIds}, this))
    , m_address(findAddress())
    , m_computerName(parts.computerName)
    , m_announcement(std::move(parts.announcer), parts.fourclipVersion, [this] { emit announcementChanged(); })
{
    m_webSocketChannel = makeChannel({m_webSocket, &ApiSettings::webSocketEnabled, &ApiSettings::webSocketPort,
                                      ApiSettings::DefaultWebSocketPort, QStringLiteral("ws://%1:%2"),
                                      ApiClientInfo::FourclipProtocol});
    m_httpChannel = makeChannel({m_http, &ApiSettings::httpEnabled, &ApiSettings::httpPort,
                                 ApiSettings::DefaultHttpPort, QStringLiteral("http://%1:%2/api/v1"), {}});
    m_obsWebSocketChannel = makeChannel({m_obsWebSocket, &ApiSettings::obsWebSocketEnabled,
                                         &ApiSettings::obsWebSocketPort, ApiSettings::DefaultObsWebSocketPort,
                                         QStringLiteral("ws://%1:%2"), ApiClientInfo::ObsWebSocketProtocol});
    connect(m_webSocketChannel, &ApiChannel::statusChanged, this, &ApiController::webSocketStatusChanged);
    connect(m_httpChannel, &ApiChannel::statusChanged, this, &ApiController::httpStatusChanged);
    connect(this, &ApiController::webSocketStatusChanged, this, &ApiController::updateEndpoint);
    connect(this, &ApiController::httpStatusChanged, this, &ApiController::updateEndpoint);
    connect(this, &ApiController::addressChanged, this, &ApiController::updateEndpoint);
    connectServers();
    for (ApiChannel *channel : channels())
        channel->restart();
    updateEndpoint();
}

// Os canais leem os servidores e os servidores usam o protocolo, as funções e o token (membros):
// saem nessa ordem, antes deles. O registro de tokens e o pareamento são filhos e saem depois,
// sem usar mais nada.
ApiController::~ApiController()
{
    m_announcement.update({}); // sai da rede antes de os servidores fecharem
    disconnect(this, nullptr, this, nullptr); // fechar os servidores muda o status: nada de updateEndpoint
    qDeleteAll(channels());
    delete m_webSocket;
    delete m_http;
    delete m_obsWebSocket;
}

void ApiController::setWebSocketEnabled(bool on)
{
    m_webSocketChannel->setEnabled(on);
}

void ApiController::setWebSocketPort(int port)
{
    m_webSocketChannel->setPort(port);
}

bool ApiController::webSocketRunning() const
{
    return m_webSocketChannel->running();
}

QString ApiController::webSocketStatus() const
{
    return m_webSocketChannel->status();
}

QString ApiController::webSocketAddress() const
{
    return m_webSocketChannel->address();
}

void ApiController::setHttpEnabled(bool on)
{
    m_httpChannel->setEnabled(on);
}

void ApiController::setHttpPort(int port)
{
    m_httpChannel->setPort(port);
}

bool ApiController::httpRunning() const
{
    return m_httpChannel->running();
}

QString ApiController::httpStatus() const
{
    return m_httpChannel->status();
}

QString ApiController::httpAddress() const
{
    return m_httpChannel->address();
}

void ApiController::regenerateToken()
{
    m_token.regenerate();
    m_webSocket->disconnectToken(ApiPrincipalTokenId);
    m_obsWebSocket->disconnectToken(ApiPrincipalTokenId);
    qCInfo(lcApi) << "Token da API trocado";
    emit tokenChanged();
    retryBlocked(); // um servidor parado por falta de token agora pode ligar
}

// Os ids são únicos entre os dois servidores WebSocket (m_clientIds): só um deles tem o cliente.
void ApiController::disconnectClient(int clientId)
{
    if (!m_webSocket->disconnectClient(clientId))
        m_obsWebSocket->disconnectClient(clientId);
}

void ApiController::restoreDefaults()
{
    apply(ApiSettings{});
}

void ApiController::refreshAddress()
{
    const QString address = findAddress();
    if (address == m_address)
        return;
    m_address = address;
    for (ApiChannel *channel : channels())
        channel->setHost(address);
    emit addressChanged();
}

void ApiController::retranslate()
{
    for (ApiChannel *channel : channels())
        channel->updateStatus();
}

ApiChannel *ApiController::makeChannel(const ApiChannel::Spec &spec)
{
    auto *channel = new ApiChannel({spec, &m_config, m_clients, [this] { return ensureToken(); },
                                    [this](const ApiSettings &next) { apply(next); }},
                                   this);
    channel->setHost(m_address);
    return channel;
}

QList<ApiChannel *> ApiController::channels() const
{
    return {m_webSocketChannel, m_httpChannel, m_obsWebSocketChannel};
}

// Os dois servidores WebSocket mostram os clientes na mesma lista; token revogado derruba
// quem entrou com ele em qualquer um deles.
void ApiController::connectServers()
{
    connect(m_webSocket, &WebSocketApiServer::clientConnected, m_clients, &ApiClientModel::add);
    connect(m_webSocket, &WebSocketApiServer::clientDisconnected, m_clients, &ApiClientModel::remove);
    connect(m_obsWebSocket, &ObsWebSocketServer::clientConnected, m_clients, &ApiClientModel::add);
    connect(m_obsWebSocket, &ObsWebSocketServer::clientDisconnected, m_clients, &ApiClientModel::remove);
    connect(m_tokens, &ApiTokenRegistry::revoked, m_webSocket, &WebSocketApiServer::disconnectToken);
    connect(m_tokens, &ApiTokenRegistry::revoked, m_obsWebSocket, &ObsWebSocketServer::disconnectToken);
    connect(m_tokens, &ApiTokenRegistry::renamed, m_clients, &ApiClientModel::renameToken);
}

void ApiController::apply(const ApiSettings &next)
{
    if (next == m_config)
        return;
    const ApiSettings previous = m_config;
    m_config = next;
    save();
    emit settingsChanged();
    for (ApiChannel *channel : channels())
        channel->settingsApplied(previous);
    retryBlocked();
    if (previous.webSocketPort != next.webSocketPort || previous.httpPort != next.httpPort)
        emit addressChanged();
}

// Um canal ligado que não abriu (porta em uso, sem token) tenta de novo quando outro muda.
void ApiController::retryBlocked()
{
    for (ApiChannel *channel : channels())
        channel->retryIfBlocked();
}

// false se o cofre não deixou ler o token: o servidor fica parado em vez de criar outro token
// por cima do salvo (os aparelhos configurados perderiam o acesso).
bool ApiController::ensureToken()
{
    if (!m_token.isEmpty())
        return true;
    if (m_token.ensure().isEmpty())
        return false;
    emit tokenChanged();
    return true;
}

void ApiController::save() const
{
    const QVariantMap map = m_config.toMap();
    for (auto it = map.cbegin(); it != map.cend(); ++it)
        m_settings->setValue(SettingsGroup + QLatin1Char('/') + it.key(), it.value());
}

ApiSettings ApiController::load(QSettings *settings)
{
    QVariantMap map;
    settings->beginGroup(SettingsGroup);
    for (const QString &key : settings->childKeys())
        map.insert(key, settings->value(key));
    settings->endGroup();
    return ApiSettings::fromMap(map);
}

// Só as portas que estão abertas de fato: um servidor ligado com a porta ocupada não vai no QR.
void ApiController::updateEndpoint()
{
    ApiEndpoint endpoint;
    endpoint.host = m_address;
    endpoint.webSocketPort = webSocketRunning() ? m_webSocket->port() : 0;
    endpoint.httpPort = httpRunning() ? m_http->port() : 0;
    endpoint.name = m_computerName;
    m_pairing->setEndpoint(endpoint);
    m_state->setEndpoint(endpoint);
    m_announcement.update(endpoint);
}

// O primeiro IPv4 de verdade (sem loopback nem 169.254, que é rede sem DHCP); senão o próprio.
QString ApiController::findAddress()
{
    for (const QHostAddress &address : QNetworkInterface::allAddresses()) {
        if (address.protocol() == QAbstractSocket::IPv4Protocol && !address.isLoopback() && !address.isLinkLocal())
            return address.toString();
    }
    return QHostAddress(QHostAddress::LocalHost).toString();
}

} // namespace fourclip
