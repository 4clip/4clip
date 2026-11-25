#include "ExternalPluginSet.h"

#include "ExternalPluginStatus.h"
#include "InstalledPluginSpec.h"
#include "Logging.h"
#include "PluginRegistry.h"

#include <utility>

namespace fourclip {

ExternalPluginSet::ExternalPluginSet(PluginRegistry *registry, ExternalPluginOptions options, QObject *parent)
    : QObject(parent)
    , m_registry(registry)
    , m_options(std::move(options))
{
    Q_ASSERT(registry);
}

void ExternalPluginSet::add(const plugin::packages::InstalledPlugin &installed, const QString &problem)
{
    auto plugin = std::make_unique<ExternalPlugin>(specFor(installed), m_options);
    const QString id = plugin->manifest().id;
    watch(id, plugin.get());
    m_plugins.insert(id, plugin.get());
    m_registry->add(std::move(plugin), {PluginRegistry::Origin::External, problem});
    qCInfo(lcPlugins) << "Plugin instalado no registro:" << id << installed.version;
}

// Só plugins deste conjunto: um id que está no registro mas não aqui é um plugin do 4clip.
void ExternalPluginSet::replace(const plugin::packages::InstalledPlugin &installed, const QString &problem)
{
    if (!contains(installed.id))
        return;
    const bool wasActive = m_registry->isActive(installed.id);
    remove(installed.id);
    add(installed, problem);
    if (wasActive)
        m_registry->activate(installed.id);
}

void ExternalPluginSet::remove(const QString &pluginId)
{
    if (!m_plugins.remove(pluginId))
        return;
    m_registry->remove(pluginId);
}

void ExternalPluginSet::endProcesses(const QString &pluginId)
{
    if (const QPointer<ExternalPlugin> plugin = m_plugins.value(pluginId))
        plugin->endLeavingProcesses();
}

ExternalPluginStatus *ExternalPluginSet::status(const QString &pluginId) const
{
    const QPointer<ExternalPlugin> plugin = m_plugins.value(pluginId);
    return plugin ? plugin->status() : nullptr;
}

void ExternalPluginSet::watch(const QString &pluginId, ExternalPlugin *plugin)
{
    connect(plugin->status(), &ExternalPluginStatus::stateChanged, this,
            [this, pluginId] { emit statusChanged(pluginId); });
    connect(plugin->status(), &ExternalPluginStatus::logChanged, this, [this, pluginId] { emit logChanged(pluginId); });
}

} // namespace fourclip
