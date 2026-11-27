#pragma once

#include "PluginActions.h"
#include "PluginContext.h"
#include "PluginDraftRequests.h"
#include "FourclipPlugin.h"

#include <QJsonObject>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>
#include <memory>
#include <optional>
#include <vector>

class QSettings;

namespace fourclip {

// Plugins do 4clip (Configurações › Plugins), exposto ao QML como App.plugins.
// Guarda quais estão ativos (QSettings), ativa e desativa, avisa os plugins quando os inputs
// deles mudam e leva ações de atalhos, gatilhos e cartões até eles.
class PluginRegistry : public QObject, public PluginActions
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // [{id, name, version, vendor, description, permissions, active, settingsPage, problem, external}]
    Q_PROPERTY(QVariantList plugins READ plugins NOTIFY changed)
    // Tipos de input dos plugins ativos, para o "Adicionar input":
    // [{plugin, typeId, name, category, hint, formQml, draftControlsQml}]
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

    // De onde veio o plugin: vem com o 4clip ou foi instalado (pacote .4clipplugin, processo
    // separado). O registro trata os dois igual; a origem só vai para a tela.
    enum class Origin { Builtin, External };
    // Ativo ou não na primeira vez que o 4clip abre com o plugin (nenhuma escolha guardada). Depois
    // vale a escolha do operador em Configurações › Plugins.
    enum class FirstRun { Inactive, Active };

    struct Source
    {
        Origin origin = Origin::Builtin;
        // Motivo (traduzido) de não ativar, vindo de quem instalou: sem assinatura sem a opção
        // de desenvolvedor, arquivos alterados, outra plataforma. Vazio: nenhum.
        QString problem;
        // Nenhum plugin que vem com o 4clip começa ativo; o mecanismo fica para um plugin sem rede,
        // segredo nem conta de que um modelo precise. Os outros esperam o operador ligar.
        FirstRun firstRun = FirstRun::Inactive;
    };

    PluginRegistry(QSettings *settings, PluginContext::Services services, QObject *parent = nullptr);
    ~PluginRegistry() override;

    // Chame antes de activateSaved() para os que já existem ao abrir o 4clip; um plugin
    // instalado depois entra a qualquer momento. Id repetido: fica o primeiro (veja contains).
    void add(std::unique_ptr<plugin::FourclipPlugin> plugin); // um plugin que vem com o 4clip
    void add(std::unique_ptr<plugin::FourclipPlugin> plugin, const Source &source);
    // Desativa (sem mudar a escolha guardada) e tira do registro. false se não havia.
    bool remove(const QString &pluginId);
    bool contains(const QString &pluginId) const { return find(pluginId) != nullptr; }
    bool isActive(const QString &pluginId) const;
    // Problema vindo de quem instalou. Com problema o plugin para; sem ele, volta se estava
    // ativo da última vez (a escolha guardada não muda).
    void setProblem(const QString &pluginId, const QString &problem);
    // Ativa os que estavam ativos da última vez.
    void activateSaved();

    QVariantList plugins() const;
    QVariantList inputTypes() const;
    QVariantList windows() const;

    Q_INVOKABLE void activate(const QString &pluginId);
    Q_INVOKABLE void deactivate(const QString &pluginId);
    // Objeto de controle que o plugin registrou (QML do plugin); nullptr se inativo.
    Q_INVOKABLE QObject *controller(const QString &pluginId) const;
    // Do input de plugin: {plugin, typeId, name, tabQml, cardActions: [{id, label, icon}], active,
    // rundownCues (id da consulta de itens da Programação; vazio sem ela)}.
    Q_INVOKABLE QVariantMap inputInfo(int inputId) const;
    // O tipo `typeId` do plugin ativo `pluginId`, como em inputTypes; vazio se não há.
    Q_INVOKABLE QVariantMap inputType(const QString &pluginId, const QString &typeId) const;
    // Rascunho de um input novo do tipo (para InputsController.add).
    Q_INVOKABLE QVariantMap newDraft(const QString &pluginId, const QString &typeId) const;
    // Para os botões do cartão e do painel. false se não havia o que fazer.
    Q_INVOKABLE bool run(const QString &actionId, int inputId);

    void retranslate();
    // Resolução do projeto (PluginHost::frameSize). Mudou: os plugins ativos são avisados
    // (FourclipPlugin::frameSizeChanged).
    void setFrameSize(QSize size);
    // Eventos dos plugins ativos. Nome repetido entre plugins: vale o do primeiro da lista.
    QList<DeclaredEvent> events() const;

    // Para a API: a ação existe num plugin ativo (inclusive as que pedem parâmetros, que não
    // entram em actionList); e rodá-la com parâmetros (FourclipPlugin::runActionWith).
    bool hasAction(const QString &actionId) const { return ownerOfAction(actionId) != nullptr; }
    // A ação de um plugin ativo (parâmetros, remote); nullopt se não há.
    std::optional<plugin::Action> action(const QString &actionId) const;
    bool runActionWith(const QString &actionId, InputId input, const QVariantMap &params);
    // Consulta (FourclipPlugin::query) ao primeiro plugin ativo que a conhece; nullopt se nenhum.
    std::optional<QVariantMap> query(const QString &queryId, const QVariantMap &params);
    // Prévia dos rascunhos de plugin no "Adicionar input" (DraftPreviewController).
    PluginDrafts *drafts() { return &m_drafts; }
    // Estados públicos dos plugins ativos (PluginHost::publishState), por chave: {"hymnal": {...}}.
    // Chave repetida entre plugins: vale a do primeiro da lista.
    QJsonObject apiStates() const;

    // PluginActions (só as ações sem parâmetros: atalhos e gatilhos não têm como mandá-los)
    QList<Info> actionList() const override;
    QString actionLabel(const QString &actionId) const override;
    bool runAction(const QString &actionId, InputId input) override;
    bool step(InputId input, int delta) override;
    bool first(InputId input) override;

signals:
    void changed();
    // Um plugin ativo publicou um evento que ele declarou (PluginHost::publishEvent).
    void eventPublished(const QString &event, const QJsonObject &data);
    // apiStates() mudou (um plugin publicou estado, ou saiu levando o dele).
    void apiStatesChanged();

private:
    struct Entry
    {
        std::unique_ptr<plugin::FourclipPlugin> plugin;
        std::unique_ptr<PluginContext> context;
        plugin::Manifest manifest;
        bool active = false;
        Origin origin = Origin::Builtin;
        FirstRun firstRun = FirstRun::Inactive;
        QString apiProblem;    // feito para outra versão da API
        QString sourceProblem; // vindo de quem instalou (Source::problem)

        QString problem() const { return sourceProblem.isEmpty() ? apiProblem : sourceProblem; }
    };

    Entry *find(const QString &pluginId);
    bool runTypeAction(InputId input, const std::function<QString(const plugin::InputType &)> &pick);
    const Entry *find(const QString &pluginId) const;
    const Entry *ownerOf(InputId input) const;
    PluginDraftRequests::Target draftTarget(const QString &pluginId) const;
    const Entry *ownerOfAction(const QString &actionId) const;
    const Entry *ownerOfEvent(const QString &event) const;
    bool publishFromPlugin(const QString &pluginId, const QString &event, const QJsonObject &data);
    void start(Entry &entry);
    void stop(Entry &entry);
    void saveActive(const Entry &entry);
    bool wasActive(const Entry &entry) const;
    void watchInputs();
    void scheduleInputsChanged();
    void notifyInputsChanged();
    static QVariantMap describe(const Entry &entry);

    QSettings *m_settings = nullptr;
    PluginContext::Services m_services;
    std::vector<Entry> m_entries;
    PluginDraftRequests m_drafts;
    bool m_notifyPending = false;
    QSize m_frameSize{1920, 1080};
};

} // namespace fourclip
