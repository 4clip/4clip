#pragma once

#include "PluginHost.h"

#include <QDir>
#include <QHash>
#include <QPair>
#include <QPointer>
#include <QTemporaryDir>

// PluginHost falso para os testes da área external: guarda o que chegou e tem inputs fixos.
class ExtFakeHost final : public take::plugin::PluginHost
{
public:
    QList<take::plugin::InputType> types;
    QList<take::plugin::Action> actions;
    QList<take::plugin::InputRef> ownInputs;
    QList<take::InputId> onAir;
    QHash<take::InputId, QString> frames;
    QHash<take::InputId, QString> statuses;
    QHash<take::InputId, QVariantMap> states;
    QList<QPair<QString, QVariantMap>> events;
    QHash<QString, QString> secrets;
    QHash<take::InputId, take::plugin::WebPage> webPages;
    bool showsWeb = false;
    QUrl settingsPage;
    QUrl window;
    QPointer<QObject> controller;
    QTemporaryDir storage;

    void registerInputType(const take::plugin::InputType &type) override { types.append(type); }
    void registerAction(const take::plugin::Action &action) override { actions.append(action); }
    void registerSettingsPage(const QUrl &qml) override { settingsPage = qml; }
    void registerWindow(const QUrl &qml) override { window = qml; }
    void registerController(QObject *object) override { controller = object; }
    QString storagePath() const override { return storage.path(); }
    QString readSecret(const QString &key) const override { return secrets.value(key); }
    bool writeSecret(const QString &key, const QString &value) override
    {
        secrets.insert(key, value);
        return true;
    }
    void removeSecret(const QString &key) override { secrets.remove(key); }
    QList<take::plugin::InputRef> inputs() const override { return ownInputs; }
    void setInputState(take::InputId input, const QVariantMap &state) override { states.insert(input, state); }
    void setInputFrame(take::InputId input, const QString &file) override { frames.insert(input, file); }
    void setInputStatus(take::InputId input, const QString &status) override { statuses.insert(input, status); }
    bool showsWebPages() const override { return showsWeb; }
    bool setInputWebPage(take::InputId input, const take::plugin::WebPage &page) override
    {
        webPages.insert(input, page);
        return showsWeb;
    }
    QList<take::InputId> inputsOnAir() const override { return onAir; }
    bool publishEvent(const QString &name, const QVariantMap &data) override
    {
        events.append({name, data});
        return true;
    }

    int actionCount(const QString &id) const
    {
        int count = 0;
        for (const take::plugin::Action &action : actions)
            count += action.id == id ? 1 : 0;
        return count;
    }
};
