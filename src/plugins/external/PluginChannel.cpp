#include "PluginChannel.h"

#include "BridgeProtocol.h"
#include "ExternalLogging.h"
#include "PluginToken.h"

#include <QLocalServer>
#include <QLocalSocket>
#include <QRandomGenerator>

namespace take {

namespace {

constexpr int ServerNameRandomBits = 64;

QString randomServerName()
{
    const quint64 value = QRandomGenerator::system()->generate64();
    return QStringLiteral("take-plugin-%1").arg(value, ServerNameRandomBits / 4, 16, QLatin1Char('0'));
}

} // namespace

PluginChannel::PluginChannel(int handshakeTimeoutMs, QObject *parent)
    : QObject(parent)
    , m_server(new QLocalServer(this))
    , m_token(PluginToken::generate())
{
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    m_server->setMaxPendingConnections(1);
    m_timeout.setSingleShot(true);
    m_timeout.setInterval(handshakeTimeoutMs);
    connect(m_server, &QLocalServer::newConnection, this, &PluginChannel::accept);
    connect(&m_timeout, &QTimer::timeout, this, [this] { reject(tr("O plugin não se apresentou a tempo.")); });
}

bool PluginChannel::listen()
{
    if (m_server->listen(randomServerName()))
        return true;
    qCWarning(lcPluginsExternal) << "Canal do plugin não abriu:" << m_server->errorString();
    return false;
}

QString PluginChannel::serverName() const
{
    return m_server->fullServerName();
}

// Uma conexão só: o servidor fecha na hora, e ninguém mais entra pelo mesmo nome.
void PluginChannel::accept()
{
    QLocalSocket *socket = m_server->nextPendingConnection();
    m_server->close();
    if (!socket || m_socket)
        return;
    m_socket = socket;
    connect(socket, &QLocalSocket::readyRead, this, &PluginChannel::readToken);
    connect(socket, &QLocalSocket::disconnected, this,
            [this] { reject(tr("O plugin fechou o canal antes de se apresentar.")); });
    m_timeout.start();
    readToken();
}

void PluginChannel::readToken()
{
    if (!m_socket)
        return;
    if (!m_socket->canReadLine()) {
        if (m_socket->bytesAvailable() > plugin::bridge::MaxTokenLineBytes)
            reject(tr("O plugin mandou uma apresentação inválida."));
        return;
    }
    const QByteArray line = m_socket->readLine(plugin::bridge::MaxTokenLineBytes + 1).trimmed();
    if (!PluginToken::matches(m_token, line)) {
        reject(tr("O plugin mandou uma apresentação inválida."));
        return;
    }
    m_timeout.stop();
    QLocalSocket *socket = m_socket;
    m_socket.clear();
    socket->disconnect(this);
    emit authenticated(socket);
}

void PluginChannel::reject(const QString &reason)
{
    m_timeout.stop();
    m_server->close();
    if (QLocalSocket *socket = m_socket) {
        m_socket.clear();
        socket->disconnect(this);
        socket->abort();
        socket->deleteLater();
    }
    qCWarning(lcPluginsExternal) << "Canal do plugin recusado:" << reason;
    emit rejected(reason);
}

} // namespace take
