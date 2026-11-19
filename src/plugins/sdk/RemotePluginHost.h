#pragma once

#include "PluginHost.h"

class PluginBridgeReplica;

namespace take::plugin::sdk {

// O PluginHost dentro do processo do plugin: cada chamada vai ao Take pelo PluginBridge.
// readSecret, writeSecret e publishEvent esperam a resposta (no processo do plugin, com tempo
// limite); inputs, inputsOnAir e storagePath leem o que o Take mandou por último.
// Páginas, janelas e controladores QML ainda não atravessam processos: ficam no log.
class RemotePluginHost final : public PluginHost
{
public:
    static constexpr int ReplyTimeoutMs = 5000;

    explicit RemotePluginHost(PluginBridgeReplica &bridge);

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
    void setInputStatus(InputId input, const QString &status) override;
    QList<InputId> inputsOnAir() const override;
    bool publishEvent(const QString &name, const QVariantMap &data) override;

private:
    PluginBridgeReplica *m_bridge = nullptr;
};

} // namespace take::plugin::sdk
