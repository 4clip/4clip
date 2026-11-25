#include "HostBridge.h"

#include "BridgeCodec.h"
#include "BridgeProtocol.h"
#include "BridgeRules.h"
#include "ExternalLogging.h"

namespace fourclip {

HostBridge::HostBridge(const ExternalPluginSpec &spec, plugin::PluginHost *host, QObject *parent)
    : PluginBridgeSimpleSource(parent)
    , m_spec(spec)
    , m_qml(spec.workingDirectory)
    , m_host(host)
{
    refreshFromHost();
}

void HostBridge::detachHost()
{
    m_host = nullptr;
}

void HostBridge::refreshFromHost()
{
    if (!m_host)
        return;
    setInputs(plugin::bridge::toList(m_host->inputs()));
    setInputsOnAir(plugin::bridge::toList(m_host->inputsOnAir()));
    setStoragePath(m_host->storagePath());
    setShowsWebPages(m_host->showsWebPages());
}

int HostBridge::requestAction(const QString &actionId, InputId input)
{
    refreshFromHost(); // a ação costuma olhar o que está no ar agora
    const int requestId = m_nextRequest++;
    emit runActionRequested(requestId, actionId, input);
    return requestId;
}

bool HostBridge::hello(int apiVersion)
{
    if (m_greeted || !m_host)
        return m_greeted;
    if (!BridgeRules::acceptsApi(apiVersion)) {
        refuse("hello", QString::number(apiVersion));
        return false;
    }
    m_greeted = true;
    emit greeted();
    return true;
}

void HostBridge::registerInputType(const QVariantMap &type)
{
    if (!isOpen())
        return;
    const std::optional<plugin::InputType> accepted = BridgeRules::inputType(type, m_spec, m_qml);
    if (!accepted)
        return refuse("registerInputType", type.value(QStringLiteral("typeId")).toString());
    m_host->registerInputType(*accepted);
}

void HostBridge::registerAction(const QVariantMap &action)
{
    if (!isOpen())
        return;
    const std::optional<plugin::Action> accepted = BridgeRules::action(action, m_spec);
    if (!accepted)
        return refuse("registerAction", action.value(QStringLiteral("id")).toString());
    m_actions.insert(accepted->id);
    m_host->registerAction(*accepted);
}

void HostBridge::setInputState(int input, const QVariantMap &state)
{
    if (!isOpen() || !ownsInput(input))
        return;
    if (!BridgeRules::fitsLimit(state))
        return refuse("setInputState", QString::number(input));
    m_host->setInputState(input, state);
}

void HostBridge::setInputFrame(int input, const QString &imageFile)
{
    if (!isOpen() || !ownsInput(input))
        return;
    if (!BridgeRules::isInside(m_host->storagePath(), imageFile))
        return refuse("setInputFrame", imageFile);
    m_host->setInputFrame(input, imageFile);
}

void HostBridge::setInputStatus(int input, const QString &status)
{
    if (isOpen() && ownsInput(input))
        m_host->setInputStatus(input, status.left(BridgeRules::MaxStatusLength));
}

bool HostBridge::setInputWebPage(int input, const QVariantMap &page)
{
    if (!isOpen() || !ownsInput(input))
        return false;
    const std::optional<plugin::WebPage> accepted = BridgeRules::webPage(page, m_spec, m_localServerPort);
    if (!accepted) {
        refuse("setInputWebPage", page.value(QStringLiteral("url")).toString().left(BridgeRules::MaxWebPageUrlLength));
        return false;
    }
    return m_host->setInputWebPage(input, *accepted);
}

void HostBridge::registerSettingsPage(const QString &file)
{
    if (!isOpen())
        return;
    if (const QUrl url = packageQml("registerSettingsPage", file); !url.isEmpty())
        m_host->registerSettingsPage(url);
}

void HostBridge::registerWindow(const QString &file)
{
    if (!isOpen())
        return;
    if (const QUrl url = packageQml("registerWindow", file); !url.isEmpty())
        m_host->registerWindow(url);
}

// Um controlador por plugin, sempre com o nome combinado: a sessão pega a réplica dinâmica.
void HostBridge::registerController(const QString &name)
{
    if (!isOpen())
        return;
    if (name != QLatin1String(plugin::bridge::ControllerSourceName))
        return refuse("registerController", name.left(BridgeRules::MaxStatusLength));
    emit controllerRequested(name);
}

void HostBridge::attachController(QObject *controller)
{
    if (isOpen() && controller)
        m_host->registerController(controller);
}

bool HostBridge::publishEvent(const QString &name, const QVariantMap &data)
{
    if (!isOpen())
        return false;
    if (!BridgeRules::fitsLimit(data)) {
        refuse("publishEvent", name);
        return false;
    }
    return m_host->publishEvent(name, data);
}

QString HostBridge::readSecret(const QString &key)
{
    return maySecret(key) ? m_host->readSecret(key) : QString();
}

bool HostBridge::writeSecret(const QString &key, const QString &value)
{
    if (!maySecret(key) || value.size() > BridgeRules::MaxSecretValueLength)
        return false;
    return m_host->writeSecret(key, value);
}

void HostBridge::removeSecret(const QString &key)
{
    if (maySecret(key))
        m_host->removeSecret(key);
}

void HostBridge::actionFinished(int requestId, bool done)
{
    qCDebug(lcPluginsExternal) << "Ação do plugin terminou:" << m_spec.manifest.id << requestId << done;
}

bool HostBridge::ownsInput(int input) const
{
    if (BridgeRules::owns(*m_host, input))
        return true;
    refuse("input", QString::number(input));
    return false;
}

bool HostBridge::maySecret(const QString &key) const
{
    if (!isOpen())
        return false;
    if (BridgeRules::mayUseSecrets(m_spec) && BridgeRules::isValidSecretKey(key))
        return true;
    refuse("secret", key.left(BridgeRules::MaxSecretKeyLength));
    return false;
}

QUrl HostBridge::packageQml(const char *what, const QString &file) const
{
    const QUrl url = m_qml.resolve(file);
    if (url.isEmpty())
        refuse(what, QStringLiteral("%1 %2").arg(file.left(BridgeRules::MaxStatusLength), m_qml.problem()));
    return url;
}

void HostBridge::refuse(const char *what, const QString &detail) const
{
    qCWarning(lcPluginsExternal) << "Plugin externo: chamada recusada" << m_spec.manifest.id
                                 << QLatin1String(what) << detail;
}

} // namespace fourclip
