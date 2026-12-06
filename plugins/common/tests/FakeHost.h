#pragma once

#include "PluginHost.h"

#include <QHash>
#include <QImage>
#include <QTemporaryDir>

namespace fourclip::plugincommon::test {

// PluginHost de mentira: guarda o que o plugin pediu (estado, quadro, linha do cartão, eventos).
class FakeHost final : public plugin::PluginHost
{
public:
    void registerInputType(const plugin::InputType &type) override { types.append(type); }
    void registerAction(const plugin::Action &action) override { actions.append(action); }
    void registerSettingsPage(const QUrl &qml) override { settingsPage = qml; }
    void registerWindow(const QUrl &qml) override { window = qml; }
    void registerController(QObject *object) override { controller = object; }
    QString storagePath() const override { return dir.path(); }
    QString readSecret(const QString &key) const override { return secrets.value(key); }
    bool writeSecret(const QString &key, const QString &value) override
    {
        secrets.insert(key, value);
        return true;
    }
    void removeSecret(const QString &key) override { secrets.remove(key); }
    QList<plugin::InputRef> inputs() const override { return refs; }
    void setInputState(InputId input, const QVariantMap &state) override
    {
        for (plugin::InputRef &ref : refs) {
            if (ref.id == input)
                ref.state = state;
        }
    }
    void setInputFrame(InputId input, const QString &file) override { frames.insert(input, file); }
    bool acceptsFrameImages() const override { return frameImagesAccepted; }
    void setInputFrameImage(InputId input, const QImage &image) override
    {
        frameImages.insert(input, image);
        ++frameImageCount;
    }
    QSize frameSize() const override { return projectFrame; }
    bool showsWebPages() const override { return webPagesShown; }
    bool setInputWebPage(InputId input, const plugin::WebPage &page) override
    {
        if (!webPagesShown)
            return false;
        pages.insert(input, page);
        ++pageRequests;
        return true;
    }
    void setDraftFrame(int draft, const QString &file) override { draftFrames.append({draft, file}); }
    void setInputStatus(InputId input, const QString &status) override { statuses.insert(input, status); }
    void setInputPosition(InputId input, int index, int count) override { positions.insert(input, {index, count}); }
    QList<InputId> inputsOnAir() const override { return onAir; }
    QList<InputId> inputsLive() const override { return live; }
    bool publishEvent(const QString &name, const QVariantMap &data) override
    {
        events.append({name, data});
        return true;
    }

    bool publishState(const QString &key, const QVariantMap &state) override
    {
        if (state.isEmpty())
            states.remove(key);
        else
            states.insert(key, state);
        return true;
    }

    void addInput(InputId id, const QVariantMap &state = {})
    {
        refs.append({id, QStringLiteral("Hinário %1").arg(id), inputType, state});
    }

    QString inputType = QStringLiteral("hymnal"); // tipo dos inputs de addInput (ex. "bible")
    QTemporaryDir dir;
    QList<plugin::InputType> types;
    QList<plugin::Action> actions;
    QUrl settingsPage;
    QUrl window;
    QObject *controller = nullptr;
    QHash<QString, QString> secrets;
    QList<plugin::InputRef> refs;
    QHash<InputId, QString> frames;
    bool frameImagesAccepted = false;    // true: finge o motor que recebe o quadro em memória (libobs)
    QHash<InputId, QImage> frameImages; // setInputFrameImage, o último de cada input
    int frameImageCount = 0;           // setInputFrameImage, de todos os inputs
    bool webPagesShown = false;             // true: finge o motor com fonte web (obs-browser)
    QHash<InputId, plugin::WebPage> pages; // setInputWebPage, a última de cada input
    QHash<InputId, QPair<int, int>> positions; // setInputPosition: {index, count}
    int pageRequests = 0;                   // setInputWebPage aceitos, de todos os inputs
    QSize projectFrame{1920, 1080};         // frameSize: a resolução do projeto
    QList<QPair<int, QString>> draftFrames; // setDraftFrame, em ordem
    QHash<InputId, QString> statuses;
    QList<InputId> onAir;
    QList<InputId> live; // program e overlays (sem o preview)
    QList<QPair<QString, QVariantMap>> events; // publishEvent, em ordem
    QHash<QString, QVariantMap> states;        // publishState, o último de cada chave
};

} // namespace fourclip::plugincommon::test
