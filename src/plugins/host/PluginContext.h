#pragma once

#include "PluginHost.h"

#include <QHash>
#include <QJsonObject>
#include <QPointer>

#include <functional>

namespace fourclip {

class Engine;
class InputModel;
class SecretStore;

// O PluginHost de um plugin: guarda o que ele registrou e dá acesso, com escopo, aos inputs
// dele, ao cofre (prefixo "plugin/<id>/") e à pasta de dados. Criado pelo PluginRegistry.
class PluginContext final : public plugin::PluginHost
{
public:
    struct Services
    {
        InputModel *inputs = nullptr;
        Engine *engine = nullptr;
        SecretStore *secrets = nullptr;
        QString storageRoot;                       // pasta-mãe; o plugin ganha <root>/<id>
        std::function<QList<InputId>()> onAir;     // program, overlays, preview
        std::function<QList<InputId>()> live;      // program e overlays (sem o preview)
        std::function<void()> registrationChanged; // tipos, ações ou páginas mudaram
        // Evento de plugin já conferido aqui (declarado, JSON): o registro decide se sai.
        std::function<bool(const QString &pluginId, const QString &event, const QJsonObject &data)> publish;
        // Nomes de evento do próprio 4clip, que nenhum plugin declara (PluginEventRules::ReservedName).
        std::function<bool(const QString &name)> isReservedEvent;
        // O estado público de um plugin (publishState) mudou.
        std::function<void()> stateChanged;
        // Chaves do state da API que são do próprio 4clip ("program", "inputs"…).
        std::function<bool(const QString &key)> isReservedStateKey;
        // Resolução do projeto (frameSize); vazia: 1920×1080.
        std::function<QSize()> frameSize;
        // Quadro da prévia do "Adicionar input" (setDraftFrame): o registro confere o pedido.
        std::function<void(const QString &pluginId, int draft, const QString &imageFile)> draftFrame;
    };

    PluginContext(const QString &pluginId, Services services);

    void registerInputType(const plugin::InputType &type) override;
    void registerAction(const plugin::Action &action) override;
    void registerSettingsPage(const QUrl &qml) override;
    void registerWindow(const QUrl &qml) override;
    void registerController(QObject *controller) override;
    QString storagePath() const override;
    QString readSecret(const QString &key) const override;
    bool writeSecret(const QString &key, const QString &value) override;
    void removeSecret(const QString &key) override;
    QList<plugin::InputRef> inputs() const override;
    void setInputState(InputId input, const QVariantMap &state) override;
    void setInputFrame(InputId input, const QString &imageFile) override;
    bool acceptsFrameImages() const override;
    void setInputFrameImage(InputId input, const QImage &image) override;
    QSize frameSize() const override;
    bool showsWebPages() const override;
    bool setInputWebPage(InputId input, const plugin::WebPage &page) override;
    void setDraftFrame(int draft, const QString &imageFile) override;
    void setInputStatus(InputId input, const QString &status) override;
    void setInputPosition(InputId input, int index, int count) override;
    QList<InputId> inputsOnAir() const override;
    QList<InputId> inputsLive() const override;
    bool publishEvent(const QString &name, const QVariantMap &data) override;
    bool publishState(const QString &key, const QVariantMap &state) override;

    // O que o plugin registrou.
    const QList<plugin::InputType> &inputTypes() const { return m_types; }
    const QList<plugin::Action> &actions() const { return m_actions; }
    QUrl settingsPage() const { return m_settingsPage; }
    QUrl window() const { return m_window; }
    QObject *controller() const { return m_controller; }
    // Eventos que o plugin declarou e o host aceitou (PluginEventRules::validEvents).
    const QList<plugin::Event> &events() const { return m_events; }
    void setEvents(const QList<plugin::Event> &events);
    // Permissões do manifesto ("localServer" libera setInputWebPage).
    void setPermissions(const QStringList &permissions) { m_permissions = permissions; }
    // Estado público publicado (publishState), por chave.
    const QHash<QString, QJsonObject> &states() const { return m_states; }
    const plugin::InputType *typeOf(InputId input) const;
    bool owns(InputId input) const;
    QList<InputId> ownInputs(const QList<InputId> &inputs) const;
    void clearRegistrations();

private:
    QString secretKey(const QString &key) const;
    bool isLocalPage(const QUrl &url) const;

    QString m_pluginId;
    Services m_services;
    QList<plugin::InputType> m_types;
    QList<plugin::Action> m_actions;
    QUrl m_settingsPage;
    QUrl m_window;
    QPointer<QObject> m_controller;
    QList<plugin::Event> m_events;
    QHash<QString, QJsonObject> m_states;
    QStringList m_permissions;
    QList<InputId> m_webPageInputs; // inputs com página: voltam ao quadro ao desativar
};

} // namespace fourclip
