#include "PluginEventBridge.h"

#include "ApiState.h"
#include "PluginRegistry.h"
#include "WebhookController.h"

namespace fourclip {

PluginEventBridge::PluginEventBridge(
    PluginRegistry *plugins, WebhookController *webhooks, ApiState *api, QObject *parent)
    : QObject(parent)
    , m_plugins(plugins)
    , m_webhooks(webhooks)
    , m_api(api)
{
    Q_ASSERT(plugins && webhooks && api);
    connect(plugins, &PluginRegistry::changed, this, &PluginEventBridge::refreshCatalog);
    connect(plugins, &PluginRegistry::eventPublished, this, &PluginEventBridge::forward);
    refreshCatalog();
}

void PluginEventBridge::refreshCatalog()
{
    if (!m_plugins || !m_webhooks)
        return;
    QList<ExternalWebhookEvent> events;
    for (const PluginRegistry::DeclaredEvent &declared : m_plugins->events()) {
        const plugin::Event &event = declared.event;
        events.append({event.name, event.group, event.label, event.when, declared.pluginName,
                       QJsonObject::fromVariantMap(event.example)});
    }
    m_webhooks->setExternalEvents(events);
}

// Só os aceitos no catálogo. O host já recusa nomes do 4clip (Services::isReservedEvent); aqui
// é a segunda barreira, para um registro montado sem ela.
void PluginEventBridge::forward(const QString &event, const QJsonObject &data)
{
    if (!m_webhooks || !m_webhooks->isExternalEvent(event))
        return;
    m_webhooks->publishExternal(event, data);
    if (m_api)
        m_api->publishExternal(event, data);
}

} // namespace fourclip
