#pragma once

#include "PluginActions.h"
#include "PluginContext.h"
#include "TakePlugin.h"

#include <QJsonObject>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <memory>
#include <vector>

class QSettings;

namespace take {

// Plugins do Take (Configurações › Plugins), exposto ao QML como App.plugins.
// Guarda quais estão ativos (QSettings), ativa e desativa, avisa os plugins quando os inputs
// deles mudam e leva ações de atalhos, gatilhos e cartões até eles.
class PluginRegistry : public QObject, public PluginActions
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // [{id, name, version, vendor, description, permissions, active, settingsPage, problem}]
    Q_PROPERTY(QVariantList plugins READ plugins NOTIFY changed)
    // Tipos de input dos plugins ativos, para o "Adicionar input":
    // [{plugin, typeId, name, category, hint, formQml}]
    Q_PROPERTY(QVariantList inputTypes READ inputTypes NOTIFY changed)
    // Janelas próprias dos plugins ativos: [{plugin, url}] (Main.qml cria uma para cada).
    Q_PROPERTY(QVariantList windows READ windows NOTIFY changed)

public:
    // Um evento declarado por um plugin ativo (Manifest::events).
    struct DeclaredEvent
    {
        QString pluginId;
        QString pluginName;
        plugin::Event event;
    };

    PluginRegistry(QSettings *settings, PluginContext::Services services, QObject *parent = nullptr);
    ~PluginRegistry() override;

    // Plugins que vêm com o Take; chame antes de activateSaved().
    void add(std::unique_ptr<plugin::TakePlugin> plugin);
    // Ativa os que estavam ativos da última vez.
    void activateSaved();

    QVariantList plugins() const;
    QVariantList inputTypes() const;
    QVariantList windows() const;

    Q_INVOKABLE void activate(const QString &pluginId);
    Q_INVOKABLE void deactivate(const QString &pluginId);
    // Objeto de controle que o plugin registrou (QML do plugin); nullptr se inativo.
    Q_INVOKABLE QObject *controller(const QString &pluginId) const;
    // Do input de plugin: {plugin, typeId, name, tabQml, cardActions: [{id, label, icon}], active}.
    Q_INVOKABLE QVariantMap inputInfo(int inputId) const;
    // Rascunho de um input novo do tipo (para InputsController.add).
    Q_INVOKABLE QVariantMap newDraft(const QString &pluginId, const QString &typeId) const;
    // Para os botões do cartão e do painel. false se não havia o que fazer.
    Q_INVOKABLE bool run(const QString &actionId, int inputId);

    void retranslate();
    // Eventos dos plugins ativos. Nome repetido entre plugins: vale o do primeiro da lista.
    QList<DeclaredEvent> events() const;

    // PluginActions
    QList<Info> actionList() const override;
    QString actionLabel(const QString &actionId) const override;
    bool runAction(const QString &actionId, InputId input) override;
    bool step(InputId input, int delta) override;

signals:
    void changed();
    // Um plugin ativo publicou um evento que ele declarou (PluginHost::publishEvent).
    void eventPublished(const QString &event, const QJsonObject &data);

private:
    struct Entry
    {
        std::unique_ptr<plugin::TakePlugin> plugin;
        std::unique_ptr<PluginContext> context;
        plugin::Manifest manifest;
        bool active = false;
        QString problem; // motivo de não ativar (versão da API)
    };

    Entry *find(const QString &pluginId);
    const Entry *find(const QString &pluginId) const;
    const Entry *ownerOf(InputId input) const;
    const Entry *ownerOfAction(const QString &actionId) const;
    const Entry *ownerOfEvent(const QString &event) const;
    bool publishFromPlugin(const QString &pluginId, const QString &event, const QJsonObject &data);
    void start(Entry &entry);
    void stop(Entry &entry);
    void saveActive(const Entry &entry);
    void watchInputs();
    void scheduleInputsChanged();
    void notifyInputsChanged();
    static QVariantMap describe(const Entry &entry);

    QSettings *m_settings = nullptr;
    PluginContext::Services m_services;
    std::vector<Entry> m_entries;
    bool m_notifyPending = false;
};

} // namespace take
