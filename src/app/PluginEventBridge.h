#pragma once

#include <QJsonObject>
#include <QObject>
#include <QPointer>

namespace fourclip {

class ApiState;
class PluginRegistry;
class WebhookController;

// Leva os eventos dos plugins (PluginRegistry) aos webhooks e à API: o catálogo dos webhooks
// acompanha os eventos declarados pelos plugins ativos, e cada evento publicado sai para os
// webhooks que o assinam e para os clientes da API. Nenhum dos lados conhece o outro.
class PluginEventBridge : public QObject
{
    Q_OBJECT

public:
    PluginEventBridge(PluginRegistry *plugins, WebhookController *webhooks, ApiState *api, QObject *parent = nullptr);

private:
    void refreshCatalog();
    void forward(const QString &event, const QJsonObject &data);

    QPointer<PluginRegistry> m_plugins;
    QPointer<WebhookController> m_webhooks;
    QPointer<ApiState> m_api;
};

} // namespace fourclip
