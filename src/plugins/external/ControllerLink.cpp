#include "ControllerLink.h"

#include "ExternalLogging.h"

#include <QLocalSocket>
#include <QRemoteObjectDynamicReplica>
#include <QRemoteObjectNode>

namespace fourclip {

ControllerLink::ControllerLink(QObject *parent)
    : QObject(parent)
    , m_node(new QRemoteObjectNode(this))
{
}

void ControllerLink::connectSocket(QLocalSocket *socket)
{
    if (m_socket) {
        socket->abort();
        socket->deleteLater();
        return;
    }
    socket->setParent(this);
    m_socket = socket;
    m_node->addClientSideConnection(socket);
    acquireWhenConnected();
}

void ControllerLink::acquire(const QString &name)
{
    if (!m_name.isEmpty())
        return;
    m_name = name;
    acquireWhenConnected();
}

QObject *ControllerLink::controller() const
{
    return m_replica && m_replica->isInitialized() ? m_replica : nullptr;
}

void ControllerLink::acquireWhenConnected()
{
    if (!m_socket || m_name.isEmpty() || m_replica)
        return;
    m_replica = m_node->acquireDynamic(m_name);
    if (!m_replica) {
        qCWarning(lcPluginsExternal) << "Controlador do plugin não chegou:" << m_name;
        return;
    }
    m_replica->setParent(this);
    connect(m_replica, &QRemoteObjectReplica::initialized, this, [this] { emit ready(m_replica); });
}

} // namespace fourclip
