#pragma once

#include "PluginHost.h"

#include <QPointer>

#include <functional>

namespace take {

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
        std::function<void()> registrationChanged; // tipos, ações ou páginas mudaram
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
    void setInputStatus(InputId input, const QString &status) override;
    QList<InputId> inputsOnAir() const override;

    // O que o plugin registrou.
    const QList<plugin::InputType> &inputTypes() const { return m_types; }
    const QList<plugin::Action> &actions() const { return m_actions; }
    QUrl settingsPage() const { return m_settingsPage; }
    QUrl window() const { return m_window; }
    QObject *controller() const { return m_controller; }
    const plugin::InputType *typeOf(InputId input) const;
    bool owns(InputId input) const;
    void clearRegistrations();

private:
    QString secretKey(const QString &key) const;

    QString m_pluginId;
    Services m_services;
    QList<plugin::InputType> m_types;
    QList<plugin::Action> m_actions;
    QUrl m_settingsPage;
    QUrl m_window;
    QPointer<QObject> m_controller;
};

} // namespace take
