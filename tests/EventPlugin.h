#pragma once

#include "FourclipPlugin.h"

namespace fourclip::test {

// Plugin de teste que só declara eventos (Manifest::events) e guarda o host para publicar.
class EventPlugin final : public plugin::FourclipPlugin
{
public:
    EventPlugin(QString id, QList<plugin::Event> events)
        : m_id(std::move(id))
        , m_events(std::move(events))
    {
    }

    static plugin::Event event(const QString &name, const QString &group = QStringLiteral("church"))
    {
        plugin::Event event;
        event.name = name;
        event.label = QStringLiteral("Rótulo de %1").arg(name);
        event.when = QStringLiteral("Quando %1 acontece.").arg(name);
        event.group = group;
        event.example = {{QStringLiteral("number"), 15}};
        return event;
    }

    plugin::Manifest manifest() const override
    {
        plugin::Manifest manifest;
        manifest.id = m_id;
        manifest.name = QStringLiteral("Plugin %1").arg(m_id);
        manifest.version = QStringLiteral("1.0");
        manifest.events = m_events;
        return manifest;
    }
    void activate(plugin::PluginHost &host) override { m_host = &host; }
    // Guarda o host de propósito: publicar depois de desativado tem que ser recusado.
    void deactivate() override {}
    bool runAction(const QString &, InputId) override { return false; }

    bool publish(const QString &name, const QVariantMap &data) { return m_host && m_host->publishEvent(name, data); }

private:
    QString m_id;
    QList<plugin::Event> m_events;
    plugin::PluginHost *m_host = nullptr;
};

} // namespace fourclip::test
