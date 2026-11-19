#include "RemotePluginHost.h"

#include "BridgeCodec.h"
#include "SdkLogging.h"
#include "rep_PluginBridge_replica.h"

#include <QDir>

namespace take::plugin::sdk {

namespace {

template<typename T>
T answer(QRemoteObjectPendingReply<T> reply, T fallback)
{
    if (!reply.waitForFinished(RemotePluginHost::ReplyTimeoutMs) || reply.error() != QRemoteObjectPendingCall::NoError)
        return fallback;
    return reply.returnValue();
}

void notCrossingYet(const char *what)
{
    qCInfo(lcPluginSdk) << QLatin1String(what) << "ainda não atravessa processos; ignorado.";
}

} // namespace

RemotePluginHost::RemotePluginHost(PluginBridgeReplica &bridge)
    : m_bridge(&bridge)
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

void RemotePluginHost::registerSettingsPage(const QUrl &)
{
    notCrossingYet("registerSettingsPage");
}

void RemotePluginHost::registerWindow(const QUrl &)
{
    notCrossingYet("registerWindow");
}

void RemotePluginHost::registerController(QObject *)
{
    notCrossingYet("registerController");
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

} // namespace take::plugin::sdk
