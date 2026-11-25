#include "PluginRunner.h"

#include "ControllerHost.h"
#include "RemotePluginHost.h"
#include "SdkLogging.h"
#include "rep_PluginBridge_replica.h"

#include <QCoreApplication>

namespace fourclip::plugin::sdk {

PluginRunner::PluginRunner(FourclipPlugin &plugin, QObject *parent)
    : QObject(parent)
    , m_plugin(plugin)
{
}

PluginRunner::~PluginRunner()
{
    if (m_active)
        m_plugin.deactivate();
}

bool PluginRunner::connectToFourclip(const ChannelInvite &invite)
{
    if (!openSocket(invite))
        return false;
    m_node.addClientSideConnection(&m_socket);
    m_bridge.reset(m_node.acquire<PluginBridgeReplica>());
    if (!m_bridge->waitForSource(ConnectTimeoutMs) || !greet()) {
        qCCritical(lcPluginSdk) << "O 4clip não aceitou o plugin.";
        return false;
    }
    m_controllers = std::make_unique<ControllerHost>(invite);
    m_host = std::make_unique<RemotePluginHost>(*m_bridge, m_controllers.get());
    listen();
    m_plugin.activate(*m_host);
    m_active = true;
    return true;
}

bool PluginRunner::openSocket(const ChannelInvite &invite)
{
    m_socket.connectToServer(invite.serverName);
    if (!m_socket.waitForConnected(ConnectTimeoutMs)) {
        qCCritical(lcPluginSdk) << "Canal do 4clip não respondeu:" << m_socket.errorString();
        return false;
    }
    m_socket.write(invite.token + '\n');
    return m_socket.waitForBytesWritten(ConnectTimeoutMs);
}

bool PluginRunner::greet()
{
    QRemoteObjectPendingReply<bool> reply = m_bridge->hello(ApiVersion);
    return reply.waitForFinished(ConnectTimeoutMs) && reply.returnValue();
}

void PluginRunner::listen()
{
    connect(&m_socket, &QLocalSocket::disconnected, this, [this] { leave(ExitChannelClosed); });
    connect(m_bridge.get(), &PluginBridgeReplica::deactivateRequested, this, [this] { leave(0); });
    connect(m_bridge.get(), &PluginBridgeReplica::retranslateRequested, this, [this] { m_plugin.retranslate(); });
    connect(m_bridge.get(), &PluginBridgeReplica::inputsChanged, this, [this] { m_plugin.inputsChanged(); });
    connect(m_bridge.get(), &PluginBridgeReplica::runActionRequested, this, &PluginRunner::runAction);
}

void PluginRunner::runAction(int requestId, const QString &actionId, int input)
{
    const bool done = m_plugin.runAction(actionId, input);
    if (m_bridge)
        m_bridge->actionFinished(requestId, done);
}

void PluginRunner::leave(int exitCode)
{
    if (m_active)
        m_plugin.deactivate();
    m_active = false;
    QCoreApplication::exit(exitCode);
}

} // namespace fourclip::plugin::sdk
