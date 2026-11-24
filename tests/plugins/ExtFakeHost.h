#pragma once

#include "PluginHost.h"

#include <QDir>
#include <QHash>
#include <QPair>
#include <QPointer>
#include <QTemporaryDir>

// PluginHost falso para os testes da área external: guarda o que chegou e tem inputs fixos.
class ExtFakeHost final : public airo::plugin::PluginHost
{
public:
    QList<airo::plugin::InputType> types;
    QList<airo::plugin::Action> actions;
    QList<airo::plugin::InputRef> ownInputs;
    QList<airo::InputId> onAir;
    QHash<airo::InputId, QString> frames;
    QHash<airo::InputId, QString> statuses;
    QHash<airo::InputId, QVariantMap> states;
    QList<QPair<QString, QVariantMap>> events;
    QHash<QString, QString> secrets;
    QHash<airo::InputId, airo::plugin::WebPage> webPages;
    bool showsWeb = false;
    QUrl settingsPage;
    QUrl window;
    QPointer<QObject> controller;
    QTemporaryDir storage;

    void registerInputType(const airo::plugin::InputType &type) override { types.append(type); }
    void registerAction(const airo::plugin::Action &action) override { actions.append(action); }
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
    QList<airo::plugin::InputRef> inputs() const override { return ownInputs; }
    void setInputState(airo::InputId input, const QVariantMap &state) override { states.insert(input, state); }
    void setInputFrame(airo::InputId input, const QString &file) override { frames.insert(input, file); }
    void setInputStatus(airo::InputId input, const QString &status) override { statuses.insert(input, status); }
    bool showsWebPages() const override { return showsWeb; }
    bool setInputWebPage(airo::InputId input, const airo::plugin::WebPage &page) override
    {
        webPages.insert(input, page);
        return showsWeb;
    }
    QList<airo::InputId> inputsOnAir() const override { return onAir; }
    bool publishEvent(const QString &name, const QVariantMap &data) override
    {
        events.append({name, data});
        return true;
    }

    int actionCount(const QString &id) const
    {
        int count = 0;
        for (const airo::plugin::Action &action : actions)
            count += action.id == id ? 1 : 0;
        return count;
    }
};
