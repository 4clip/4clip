#pragma once

#include "ChannelInvite.h"
#include "FourclipPlugin.h"

#include <QLocalSocket>
#include <QObject>
#include <QRemoteObjectNode>

#include <memory>

class PluginBridgeReplica;

namespace fourclip::plugin::sdk {

class ControllerHost;
class RemotePluginHost;

// Liga um FourclipPlugin ao 4clip: conecta no canal local, manda o token, apresenta-se (hello) e
// então ativa o plugin. Daí em diante leva os pedidos do 4clip ao plugin e encerra o processo
// quando o 4clip pede para sair ou o canal cai.
class PluginRunner : public QObject
{
    Q_OBJECT

public:
    static constexpr int ConnectTimeoutMs = 5000;
    static constexpr int ExitChannelClosed = 1;

    explicit PluginRunner(FourclipPlugin &plugin, QObject *parent = nullptr);
    ~PluginRunner() override;

    // Bloqueia (no processo do plugin) até o 4clip aceitar a apresentação. false: desista.
    bool connectToFourclip(const ChannelInvite &invite);

private:
    bool openSocket(const ChannelInvite &invite);
    bool greet();
    void listen();
    void runAction(int requestId, const QString &actionId, int input);
    void leave(int exitCode);

    FourclipPlugin &m_plugin;
    QLocalSocket m_socket;
    QRemoteObjectNode m_node;
    std::unique_ptr<PluginBridgeReplica> m_bridge;
    std::unique_ptr<ControllerHost> m_controllers;
    std::unique_ptr<RemotePluginHost> m_host;
    bool m_active = false;
};

} // namespace fourclip::plugin::sdk
