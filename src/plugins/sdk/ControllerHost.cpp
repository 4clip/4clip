#include "ControllerHost.h"

#include "BridgeProtocol.h"
#include "SdkLogging.h"

#include <utility>

namespace fourclip::plugin::sdk {

ControllerHost::ControllerHost(ChannelInvite invite)
    : m_invite(std::move(invite))
{
}

bool ControllerHost::publish(QObject *controller)
{
    if (!controller || m_published)
        return false;
    if (m_socket.state() != QLocalSocket::ConnectedState && !open())
        return false;
    if (!m_host.enableRemoting(controller, QLatin1String(bridge::ControllerSourceName))) {
        qCWarning(lcPluginSdk) << "O controlador não pôde ser publicado:" << m_host.lastError();
        return false;
    }
    m_published = controller;
    return true;
}

bool ControllerHost::open()
{
    m_socket.connectToServer(m_invite.serverName);
    if (!m_socket.waitForConnected(ConnectTimeoutMs)) {
        qCWarning(lcPluginSdk) << "Canal dos controladores não abriu:" << m_socket.errorString();
        return false;
    }
    m_socket.write(m_invite.token + ' ' + QByteArray(bridge::ControllersRole) + '\n');
    if (!m_socket.waitForBytesWritten(ConnectTimeoutMs))
        return false;
    m_host.addHostSideConnection(&m_socket);
    return true;
}

} // namespace fourclip::plugin::sdk
