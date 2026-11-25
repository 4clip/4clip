#include "PluginSession.h"

#include "BridgeRules.h"
#include "ControllerLink.h"
#include "ExternalLogging.h"
#include "HostBridge.h"
#include "LocalServerPort.h"
#include "PluginChannel.h"
#include "PluginProcess.h"

#include <QLocalSocket>
#include <QRemoteObjectHost>

namespace fourclip {

PluginSession::PluginSession(const ExternalPluginSpec &spec, plugin::PluginHost *host, Timing timing,
                             QObject *parent)
    : QObject(parent)
    , m_spec(spec)
    , m_host(host)
    , m_timing(timing)
    , m_channel(new PluginChannel(timing.handshakeTimeoutMs, this))
    , m_process(new PluginProcess(this))
    , m_controllers(new ControllerLink(this))
{
    m_killTimer.setSingleShot(true);
    connect(&m_killTimer, &QTimer::timeout, m_process, &PluginProcess::kill);
    // Sem prazo, um executável que não conecta (ou conecta e nunca chama hello) ficaria
    // "Iniciando" para sempre, sem a RestartPolicy. Vencido, o processo morre e a sessão
    // termina como Crashed.
    m_handshakeTimer.setSingleShot(true);
    m_handshakeTimer.setInterval(timing.handshakeTimeoutMs);
    connect(&m_handshakeTimer, &QTimer::timeout, this, [this] {
        qCWarning(lcPluginsExternal) << "O plugin não se apresentou a tempo:" << m_spec.manifest.id;
        m_process->kill();
    });
    connect(m_channel, &PluginChannel::authenticated, this, &PluginSession::connectBridge);
    connect(m_channel, &PluginChannel::controllersConnected, m_controllers, &ControllerLink::connectSocket);
    connect(m_channel, &PluginChannel::rejected, m_process, &PluginProcess::kill);
    connect(m_process, &PluginProcess::output, this, &PluginSession::output);
    connect(m_process, &PluginProcess::finished, this, &PluginSession::processFinished);
    connect(m_process, &PluginProcess::failedToStart, this, [this] { finish(End::FailedToStart); });
}

void PluginSession::start()
{
    if (!m_host || !m_channel->listen()) {
        QTimer::singleShot(0, this, [this] { finish(End::FailedToStart); });
        return;
    }
    m_localServerPort = BridgeRules::mayServeLocally(m_spec) ? LocalServerPort::reserve() : 0;
    m_process->start({m_spec.executable, m_spec.workingDirectory, m_spec.manifest.id, m_host->storagePath(),
                      m_channel->serverName(), m_channel->token(), m_localServerPort});
    if (m_timing.handshakeTimeoutMs > 0)
        m_handshakeTimer.start();
}

void PluginSession::stop()
{
    m_stopRequested = true;
    if (!m_process->isRunning()) {
        QTimer::singleShot(0, this, [this] { finish(End::Stopped); });
        return;
    }
    if (isReady())
        emit m_bridge->deactivateRequested();
    m_killTimer.start(isReady() ? m_timing.stopGraceMs : 0);
}

void PluginSession::stopNow()
{
    m_stopRequested = true;
    m_process->terminate();
}

void PluginSession::detachHost()
{
    m_host = nullptr;
    if (m_bridge)
        m_bridge->detachHost();
}

bool PluginSession::isReady() const
{
    return m_bridge && m_bridge->isGreeted() && m_socket;
}

// Token conferido: só agora o socket chega ao Qt Remote Objects.
void PluginSession::connectBridge(QLocalSocket *socket)
{
    if (!m_host) {
        socket->abort();
        socket->deleteLater();
        return;
    }
    socket->setParent(this);
    m_socket = socket;
    connect(socket, &QLocalSocket::disconnected, m_process, &PluginProcess::kill);
    m_bridge = new HostBridge(m_spec, m_host, this);
    m_bridge->setLocalServerPort(m_localServerPort);
    connect(m_bridge, &HostBridge::controllerRequested, m_controllers, &ControllerLink::acquire);
    connect(m_controllers, &ControllerLink::ready, m_bridge, &HostBridge::attachController);
    connect(m_bridge, &HostBridge::greeted, &m_handshakeTimer, &QTimer::stop);
    connect(m_bridge, &HostBridge::greeted, this, &PluginSession::ready);
    m_node = new QRemoteObjectHost(this);
    m_node->addHostSideConnection(socket);
    m_node->enableRemoting(m_bridge);
}

void PluginSession::processFinished(int exitCode)
{
    qCInfo(lcPluginsExternal) << "Processo do plugin terminou:" << m_spec.manifest.id << exitCode;
    finish(m_stopRequested ? End::Stopped : End::Crashed);
}

void PluginSession::finish(End end)
{
    if (m_finished)
        return;
    m_finished = true;
    m_killTimer.stop();
    m_handshakeTimer.stop();
    if (m_bridge)
        m_bridge->detachHost();
    m_process->kill();
    emit ended(end);
}

} // namespace fourclip
