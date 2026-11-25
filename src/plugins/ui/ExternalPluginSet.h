#pragma once

#include "ExternalPlugin.h"
#include "InstalledPlugins.h"

#include <QHash>
#include <QObject>
#include <QPointer>

namespace fourclip {

class ExternalPluginStatus;
class PluginRegistry;

// Os plugins instalados dentro do PluginRegistry: cria um ExternalPlugin por plugin instalado,
// troca a versão (tira e põe de novo, ativo se estava) e avisa quando o processo de um deles
// muda de estado ou escreve no registro. O registro é o dono dos plugins.
class ExternalPluginSet : public QObject
{
    Q_OBJECT

public:
    ExternalPluginSet(PluginRegistry *registry, ExternalPluginOptions options, QObject *parent = nullptr);

    // `problem` (traduzido) não vazio: o registro mostra o plugin mas não o ativa.
    void add(const plugin::packages::InstalledPlugin &installed, const QString &problem);
    // Outra versão do mesmo plugin: a anterior para e a nova volta ativa se estava.
    void replace(const plugin::packages::InstalledPlugin &installed, const QString &problem);
    void remove(const QString &pluginId);
    // O plugin já desativado: o processo que ainda sai termina agora (antes de apagar os arquivos).
    void endProcesses(const QString &pluginId);
    bool contains(const QString &pluginId) const { return m_plugins.contains(pluginId); }
    ExternalPluginStatus *status(const QString &pluginId) const;

signals:
    void statusChanged(const QString &pluginId);
    void logChanged(const QString &pluginId);

private:
    void watch(const QString &pluginId, ExternalPlugin *plugin);

    PluginRegistry *m_registry;
    ExternalPluginOptions m_options;
    QHash<QString, QPointer<ExternalPlugin>> m_plugins;
};

} // namespace fourclip
