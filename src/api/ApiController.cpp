#include "ApiController.h"

#include "ApiClientModel.h"
#include "ApiPairing.h"
#include "ApiState.h"
#include "ApiTokenRegistry.h"
#include "HttpApiServer.h"
#include "Logging.h"
#include "WebSocketApiServer.h"

#include <QNetworkInterface>
#include <QSettings>

namespace take {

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
    , m_webSocket(new WebSocketApiServer({&m_protocol, m_state, m_tokens, m_pairing}, this))
    , m_http(new HttpApiServer({&m_functions, m_state, m_tokens}, this))
    , m_address(findAddress())
{
    m_webSocketChannel.server = m_webSocket;
    m_webSocketChannel.enabled = &ApiSettings::webSocketEnabled;
    m_webSocketChannel.port = &ApiSettings::webSocketPort;
    m_webSocketChannel.changed = &ApiController::webSocketStatusChanged;
    m_httpChannel.server = m_http;
    m_httpChannel.enabled = &ApiSettings::httpEnabled;
    m_httpChannel.port = &ApiSettings::httpPort;
    m_httpChannel.changed = &ApiController::httpStatusChanged;
    connect(m_webSocket, &WebSocketApiServer::clientConnected, m_clients, &ApiClientModel::add);
    connect(m_webSocket, &WebSocketApiServer::clientDisconnected, m_clients, &ApiClientModel::remove);
    connect(m_clients, &ApiClientModel::countChanged, this, [this] { updateStatus(m_webSocketChannel); });
    connect(m_tokens, &ApiTokenRegistry::revoked, m_webSocket, &WebSocketApiServer::disconnectToken);
    connect(m_tokens, &ApiTokenRegistry::renamed, m_clients, &ApiClientModel::renameToken);
    restart(m_webSocketChannel);
    restart(m_httpChannel);
}

// Os servidores usam o protocolo, as funções e o token (membros): saem antes deles. O registro de
// tokens e o pareamento são filhos e saem depois, sem usar mais nada.
ApiController::~ApiController()
{
    delete m_webSocket;
    delete m_http;
}

void ApiController::setWebSocketEnabled(bool on)
{
    ApiSettings next = m_config;
    next.webSocketEnabled = on;
    apply(next);
}

void ApiController::setWebSocketPort(int port)
{
    if (!ApiSettings::isValidPort(port) || portTakenByOther(&ApiSettings::webSocketPort, port))
        return;
    ApiSettings next = m_config;
    next.webSocketPort = port;
    apply(next);
}

void ApiController::setHttpEnabled(bool on)
{
    ApiSettings next = m_config;
    next.httpEnabled = on;
    apply(next);
}

void ApiController::setHttpPort(int port)
{
    if (!ApiSettings::isValidPort(port) || portTakenByOther(&ApiSettings::httpPort, port))
        return;
    ApiSettings next = m_config;
    next.httpPort = port;
    apply(next);
}

QString ApiController::webSocketAddress() const
{
    return QStringLiteral("ws://%1:%2").arg(m_address).arg(m_config.webSocketPort);
}

QString ApiController::httpAddress() const
{
    return QStringLiteral("http://%1:%2/api/v1").arg(m_address).arg(m_config.httpPort);
}

void ApiController::regenerateToken()
{
    m_token.regenerate();
    m_webSocket->disconnectToken(ApiPrincipalTokenId);
    qCInfo(lcApi) << "Token da API trocado";
    emit tokenChanged();
    retryBlocked(); // um servidor parado por falta de token agora pode ligar
}

void ApiController::disconnectClient(int clientId)
{
    m_webSocket->disconnectClient(clientId);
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
    emit addressChanged();
}

void ApiController::retranslate()
{
    updateStatus(m_webSocketChannel);
    updateStatus(m_httpChannel);
}

void ApiController::apply(const ApiSettings &next)
{
    if (next == m_config)
        return;
    const ApiSettings previous = m_config;
    m_config = next;
    save();
    emit settingsChanged();
    for (Channel *channel : {&m_webSocketChannel, &m_httpChannel}) {
        if (previous.*channel->enabled != next.*channel->enabled || previous.*channel->port != next.*channel->port)
            restart(*channel);
    }
    retryBlocked();
    if (previous.webSocketPort != next.webSocketPort || previous.httpPort != next.httpPort)
        emit addressChanged();
}

void ApiController::restart(Channel &channel)
{
    channel.server->close();
    channel.outcome = {};
    if (m_config.*channel.enabled) {
        channel.outcome = ensureToken() ? channel.server->listen(m_config.*channel.port)
                                        : ListenOutcome{ListenOutcome::Kind::NoToken, {}};
    }
    updateStatus(channel);
}

// Um canal ligado que não abriu (porta em uso, sem token) tenta de novo quando o outro muda:
// a porta pode ter sido solta por ele, ou o token pode ter sido criado.
void ApiController::retryBlocked()
{
    for (Channel *channel : {&m_webSocketChannel, &m_httpChannel}) {
        const bool blocked = channel->outcome.kind == ListenOutcome::Kind::PortInUse
            || channel->outcome.kind == ListenOutcome::Kind::NoToken;
        if (m_config.*channel->enabled && blocked)
            restart(*channel);
    }
}

// Os dois servidores na mesma porta: o segundo nunca abriria, e por causa do próprio Take.
bool ApiController::portTakenByOther(int ApiSettings::*port, int value) const
{
    const int ApiSettings::*other
        = port == &ApiSettings::webSocketPort ? &ApiSettings::httpPort : &ApiSettings::webSocketPort;
    return m_config.*other == value;
}

void ApiController::updateStatus(Channel &channel)
{
    const bool running = channel.server->isListening();
    const QString status = statusText(channel);
    if (running == channel.running && status == channel.status)
        return;
    channel.running = running;
    channel.status = status;
    emit(this->*channel.changed)();
}

QString ApiController::statusText(const Channel &channel) const
{
    const int port = m_config.*channel.port;
    if (!(m_config.*channel.enabled))
        return tr("Desligado");
    switch (channel.outcome.kind) {
    case ListenOutcome::Kind::PortInUse: return tr("Porta %1 em uso").arg(port);
    case ListenOutcome::Kind::Failed:
        return tr("Não foi possível abrir a porta %1: %2").arg(port).arg(channel.outcome.detail);
    case ListenOutcome::Kind::NoToken: return tr("Sem acesso ao token no cofre do sistema");
    case ListenOutcome::Kind::Listening: break;
    }
    const int clients = channel.server == m_webSocket ? m_clients->count() : 0;
    if (clients == 0)
        return tr("Ligado");
    return clients == 1 ? tr("Ligado · 1 conectado") : tr("Ligado · %1 conectados").arg(clients);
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

// O primeiro IPv4 de verdade (sem loopback nem 169.254, que é rede sem DHCP); senão o próprio.
QString ApiController::findAddress()
{
    for (const QHostAddress &address : QNetworkInterface::allAddresses()) {
        if (address.protocol() == QAbstractSocket::IPv4Protocol && !address.isLoopback() && !address.isLinkLocal())
            return address.toString();
    }
    return QHostAddress(QHostAddress::LocalHost).toString();
}

} // namespace take
