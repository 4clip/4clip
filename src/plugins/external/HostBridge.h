#pragma once

#include "ExternalPluginSpec.h"
#include "PackageQml.h"
#include "PluginHost.h"
#include "rep_PluginBridge_source.h"

#include <QSet>

namespace fourclip {

// A ponta do 4clip do PluginBridge.rep para um processo de plugin: confere cada chamada do
// processo (BridgeRules) e só então repassa ao PluginHost do plugin. Chamadas antes de um
// hello() aceito, ou depois de detachHost(), são ignoradas.
class HostBridge : public PluginBridgeSimpleSource
{
    Q_OBJECT

public:
    HostBridge(const ExternalPluginSpec &spec, plugin::PluginHost *host, QObject *parent = nullptr);

    // O plugin foi desativado: o host não vale mais.
    void detachHost();
    bool isGreeted() const { return m_greeted; }
    bool hasAction(const QString &actionId) const { return m_actions.contains(actionId); }
    // Copia inputs, inputs no ar e a pasta do host para as propriedades vistas pelo processo.
    void refreshFromHost();
    // Pede a ação ao processo e devolve o número do pedido (a resposta chega só para o log).
    int requestAction(const QString &actionId, InputId input);
    // Porta que o 4clip reservou para o servidor local deste processo (0: nenhuma). Só ela vale
    // em setInputWebPage.
    void setLocalServerPort(int port) { m_localServerPort = port; }
    int localServerPort() const { return m_localServerPort; }
    // A réplica do controlador pedido em registerController chegou (PluginSession): vai ao host.
    void attachController(QObject *controller);

    bool hello(int apiVersion) override;
    void registerInputType(const QVariantMap &type) override;
    void registerAction(const QVariantMap &action) override;
    void setInputState(int input, const QVariantMap &state) override;
    void setInputFrame(int input, const QString &imageFile) override;
    void setInputStatus(int input, const QString &status) override;
    bool setInputWebPage(int input, const QVariantMap &page) override;
    void registerSettingsPage(const QString &file) override;
    void registerWindow(const QString &file) override;
    void registerController(const QString &name) override;
    bool publishEvent(const QString &name, const QVariantMap &data) override;
    QString readSecret(const QString &key) override;
    bool writeSecret(const QString &key, const QString &value) override;
    void removeSecret(const QString &key) override;
    void actionFinished(int requestId, bool done) override;

signals:
    // hello() aceito: o processo está pronto para receber pedidos.
    void greeted();
    // O processo publicou o controlador `name` no canal de controladores: a sessão pega a réplica
    // e devolve com attachController.
    void controllerRequested(const QString &name);

private:
    bool isOpen() const { return m_host && m_greeted; }
    bool ownsInput(int input) const;
    bool maySecret(const QString &key) const;
    void refuse(const char *what, const QString &detail) const;
    // QML do pacote para registerSettingsPage/registerWindow; vazio (e log) se recusado.
    QUrl packageQml(const char *what, const QString &file) const;

    ExternalPluginSpec m_spec;
    PackageQml m_qml;
    plugin::PluginHost *m_host = nullptr;
    int m_localServerPort = 0;
    bool m_greeted = false;
    QSet<QString> m_actions;
    int m_nextRequest = 1;
};

} // namespace fourclip
