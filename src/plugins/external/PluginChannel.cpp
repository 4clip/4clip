#include "PluginChannel.h"

#include "BridgeProtocol.h"
#include "ExternalLogging.h"
#include "PluginToken.h"

#include <QLocalServer>
#include <QLocalSocket>
#include <QRandomGenerator>

namespace fourclip {

namespace {

constexpr int ServerNameRandomBits = 64;
constexpr int MaxPendingConnections = 2;

QString randomServerName()
{
    const quint64 value = QRandomGenerator::system()->generate64();
    return QStringLiteral("fourclip-plugin-%1").arg(value, ServerNameRandomBits / 4, 16, QLatin1Char('0'));
}

void drop(QLocalSocket *socket)
{
    socket->abort();
    socket->deleteLater();
}

} // namespace

PluginChannel::PluginChannel(int handshakeTimeoutMs, QObject *parent)
    : QObject(parent)
    , m_server(new QLocalServer(this))
    , m_token(PluginToken::generate())
{
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    m_server->setMaxPendingConnections(MaxPendingConnections);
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

// Um aperto de mão por vez: quem chega enquanto outro ainda não mandou o token é desligado.
void PluginChannel::accept()
{
    while (QLocalSocket *socket = m_server->nextPendingConnection()) {
        if (m_socket) {
            qCWarning(lcPluginsExternal) << "Canal do plugin: conexão a mais desligada.";
            drop(socket);
            continue;
        }
        m_socket = socket;
        connect(socket, &QLocalSocket::readyRead, this, &PluginChannel::readToken);
        connect(socket, &QLocalSocket::disconnected, this,
                [this] { reject(tr("O plugin fechou o canal antes de se apresentar.")); });
        m_timeout.start();
        readToken();
    }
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
    const Role role = roleOf(m_socket->readLine(plugin::bridge::MaxTokenLineBytes + 1).trimmed());
    if (role == Role::None) {
        reject(tr("O plugin mandou uma apresentação inválida."));
        return;
    }
    handOver(role);
}

// O token sempre em tempo constante; o papel depois dele, e cada papel uma vez só.
PluginChannel::Role PluginChannel::roleOf(const QByteArray &line) const
{
    const qsizetype space = line.indexOf(' ');
    const QByteArray token = space < 0 ? line : line.left(space);
    const QByteArray role = space < 0 ? QByteArray() : line.mid(space + 1);
    if (!PluginToken::matches(m_token, token))
        return Role::None;
    if (role.isEmpty())
        return m_bridgeTaken ? Role::None : Role::Bridge;
    if (role == plugin::bridge::ControllersRole)
        return m_controllersTaken ? Role::None : Role::Controllers;
    return Role::None;
}

void PluginChannel::handOver(Role role)
{
    m_timeout.stop();
    QLocalSocket *socket = m_socket;
    m_socket.clear();
    socket->disconnect(this);
    if (role == Role::Bridge)
        m_bridgeTaken = true;
    else
        m_controllersTaken = true;
    closeWhenDone();
    if (role == Role::Bridge)
        emit authenticated(socket);
    else
        emit controllersConnected(socket);
}

void PluginChannel::closeWhenDone()
{
    if (m_bridgeTaken && m_controllersTaken)
        m_server->close();
}

// Antes da ponte, a recusa derruba o processo (rejected). Depois dela, o plugin já está
// funcionando: uma conexão errada (outro programa, um controlador pedido de novo) só é desligada.
void PluginChannel::reject(const QString &reason)
{
    m_timeout.stop();
    if (QLocalSocket *socket = m_socket) {
        m_socket.clear();
        socket->disconnect(this);
        drop(socket);
    }
    if (m_bridgeTaken) {
        qCWarning(lcPluginsExternal) << "Canal do plugin: conexão a mais recusada:" << reason;
        return;
    }
    m_server->close();
    qCWarning(lcPluginsExternal) << "Canal do plugin recusado:" << reason;
    emit rejected(reason);
}

} // namespace fourclip
