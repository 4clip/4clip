#pragma once

#include "PluginHost.h"

class PluginBridgeReplica;

namespace fourclip::plugin::sdk {

class ControllerHost;

// O PluginHost dentro do processo do plugin: cada chamada vai ao 4clip pelo PluginBridge.
// readSecret, writeSecret, publishEvent e setInputWebPage esperam a resposta (no processo do
// plugin, com tempo limite); inputs, inputsOnAir, storagePath e showsWebPages leem o que o 4clip
// mandou por último. Páginas e janelas são QML do pacote, por caminho relativo à pasta dele
// ("qml/Configuracoes.qml"); o controlador vai pelo ControllerHost (réplica no 4clip).
class RemotePluginHost final : public PluginHost
{
public:
    static constexpr int ReplyTimeoutMs = 5000;

    // `controllers` opcional: sem ele, registerController só vai ao log.
    explicit RemotePluginHost(PluginBridgeReplica &bridge, ControllerHost *controllers = nullptr);

    void registerInputType(const InputType &type) override;
    void registerAction(const Action &action) override;
    void registerSettingsPage(const QUrl &qml) override;
    void registerWindow(const QUrl &qml) override;
    void registerController(QObject *controller) override;
    QString storagePath() const override;
    QString readSecret(const QString &key) const override;
    bool writeSecret(const QString &key, const QString &value) override;
    void removeSecret(const QString &key) override;
    QList<InputRef> inputs() const override;
    void setInputState(InputId input, const QVariantMap &state) override;
    void setInputFrame(InputId input, const QString &imageFile) override;
    bool showsWebPages() const override;
    bool setInputWebPage(InputId input, const WebPage &page) override;
    void setInputStatus(InputId input, const QString &status) override;
    QList<InputId> inputsOnAir() const override;
    bool publishEvent(const QString &name, const QVariantMap &data) override;

private:
    PluginBridgeReplica *m_bridge = nullptr;
    ControllerHost *m_controllers = nullptr;
};

} // namespace fourclip::plugin::sdk
