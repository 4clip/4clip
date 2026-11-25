#pragma once

#include "ExternalPluginSpec.h"
#include "PluginSession.h"
#include "RestartPolicy.h"
#include "FourclipPlugin.h"

#include <QObject>
#include <QList>
#include <QPointer>
#include <QTimer>

namespace fourclip {

class ExternalPluginStatus;

struct ExternalPluginOptions
{
    int restartDelayMs = 1000;
    int stopGraceMs = 2000;
    int handshakeTimeoutMs = 5000;
    RestartPolicy::Clock clock = RestartPolicy::steadyClock();
};

// Um plugin instalado que roda em processo separado. Para o PluginRegistry é um FourclipPlugin
// como outro qualquer: activate() inicia o processo, deactivate() pede para ele sair.
// Tudo é assíncrono: o 4clip nunca espera o plugin na thread da interface. Se o processo cai,
// os inputs dele mantêm o último quadro com "Plugin reiniciando" e ele volta (RestartPolicy).
class ExternalPlugin : public QObject, public plugin::FourclipPlugin
{
    Q_OBJECT

public:
    explicit ExternalPlugin(ExternalPluginSpec spec, ExternalPluginOptions options = {}, QObject *parent = nullptr);
    ~ExternalPlugin() override;

    const ExternalPluginSpec &spec() const { return m_spec; }
    ExternalPluginStatus *status() const { return m_status; }

    plugin::Manifest manifest() const override { return m_spec.manifest; }
    void activate(plugin::PluginHost &host) override;
    void deactivate() override;
    void inputsChanged() override;
    // Só ação já registrada pelo processo e com ele pronto. A resposta não é esperada.
    bool runAction(const QString &actionId, InputId input) override;
    void retranslate() override;
    // Desinstalar: os processos ainda no prazo de saída (deactivate) terminam agora.
    void endLeavingProcesses();

private:
    void startSession();
    void sessionEnded(PluginSession *session, PluginSession::End end);
    void restartOrFail();
    void returnInputsToFrame();
    void showOnInputs(const QString &status);
    bool isReady() const;

    ExternalPluginSpec m_spec;
    ExternalPluginOptions m_options;
    RestartPolicy m_policy;
    ExternalPluginStatus *m_status = nullptr;
    plugin::PluginHost *m_host = nullptr;
    QPointer<PluginSession> m_session;
    QList<QPointer<PluginSession>> m_leaving; // desativadas, saindo no prazo
    QTimer m_restartTimer;
};

} // namespace fourclip
