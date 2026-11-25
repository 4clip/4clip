#include "RemotePluginHost.h"

#include "BridgeCodec.h"
#include "BridgeProtocol.h"
#include "ControllerHost.h"
#include "SdkLogging.h"
#include "rep_PluginBridge_replica.h"

#include <QDir>

namespace fourclip::plugin::sdk {

namespace {

template<typename T>
T answer(QRemoteObjectPendingReply<T> reply, T fallback)
{
    if (!reply.waitForFinished(RemotePluginHost::ReplyTimeoutMs) || reply.error() != QRemoteObjectPendingCall::NoError)
        return fallback;
    return reply.returnValue();
}


} // namespace

RemotePluginHost::RemotePluginHost(PluginBridgeReplica &bridge, ControllerHost *controllers)
    : m_bridge(&bridge)
    , m_controllers(controllers)
{
}

void RemotePluginHost::registerInputType(const InputType &type)
{
    m_bridge->registerInputType(bridge::toMap(type));
}

void RemotePluginHost::registerAction(const Action &action)
{
    m_bridge->registerAction(bridge::toMap(action));
}

void RemotePluginHost::registerSettingsPage(const QUrl &qml)
{
    m_bridge->registerSettingsPage(qml.toString());
}

void RemotePluginHost::registerWindow(const QUrl &qml)
{
    m_bridge->registerWindow(qml.toString());
}

// O controlador fica neste processo; o 4clip recebe a réplica pelo canal dos controladores.
void RemotePluginHost::registerController(QObject *controller)
{
    if (!m_controllers || !m_controllers->publish(controller)) {
        qCWarning(lcPluginSdk) << "registerController: o controlador não chegou ao 4clip.";
        return;
    }
    m_bridge->registerController(QLatin1String(bridge::ControllerSourceName));
}

QString RemotePluginHost::storagePath() const
{
    const QString path = m_bridge->storagePath();
    if (!path.isEmpty())
        QDir().mkpath(path);
    return path;
}

QString RemotePluginHost::readSecret(const QString &key) const
{
    return answer(m_bridge->readSecret(key), QString());
}

bool RemotePluginHost::writeSecret(const QString &key, const QString &value)
{
    return answer(m_bridge->writeSecret(key, value), false);
}

void RemotePluginHost::removeSecret(const QString &key)
{
    m_bridge->removeSecret(key);
}

QList<InputRef> RemotePluginHost::inputs() const
{
    return bridge::inputsFromList(m_bridge->inputs());
}

void RemotePluginHost::setInputState(InputId input, const QVariantMap &state)
{
    m_bridge->setInputState(input, state);
}

void RemotePluginHost::setInputFrame(InputId input, const QString &imageFile)
{
    m_bridge->setInputFrame(input, imageFile);
}

bool RemotePluginHost::showsWebPages() const
{
    return m_bridge->showsWebPages();
}

bool RemotePluginHost::setInputWebPage(InputId input, const WebPage &page)
{
    return answer(m_bridge->setInputWebPage(input, bridge::toMap(page)), false);
}

void RemotePluginHost::setInputStatus(InputId input, const QString &status)
{
    m_bridge->setInputStatus(input, status);
}

QList<InputId> RemotePluginHost::inputsOnAir() const
{
    return bridge::idsFromList(m_bridge->inputsOnAir());
}

bool RemotePluginHost::publishEvent(const QString &name, const QVariantMap &data)
{
    return answer(m_bridge->publishEvent(name, data), false);
}

} // namespace fourclip::plugin::sdk
