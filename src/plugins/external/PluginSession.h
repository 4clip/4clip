#pragma once

#include "ExternalPluginSpec.h"
#include "PluginHost.h"

#include <QObject>
#include <QPointer>
#include <QTimer>

class QLocalSocket;
class QRemoteObjectHost;

namespace fourclip {

class ControllerLink;
class HostBridge;
class PluginChannel;
class PluginProcess;

// Uma execução do processo de um plugin: abre o canal, inicia o processo, confere o token,
// liga o Qt Remote Objects e avisa quando o plugin se apresentou ou quando tudo acabou.
// Quem reinicia é o ExternalPlugin, criando outra sessão.
class PluginSession : public QObject
{
    Q_OBJECT

public:
    struct Timing
    {
        int handshakeTimeoutMs = 0;
        int stopGraceMs = 0; // depois de pedir para sair, quanto esperar antes de matar
    };

    enum class End {
        Stopped,       // pedido com stop()
        Crashed,       // o processo saiu sozinho, o canal caiu ou o token não confere
        FailedToStart, // o canal não abriu ou o executável não iniciou
    };
    Q_ENUM(End)

    PluginSession(const ExternalPluginSpec &spec, plugin::PluginHost *host, Timing timing, QObject *parent = nullptr);

    void start();
    // Pede ao plugin para sair (deactivateRequested) e mata depois de stopGraceMs. Assíncrono.
    void stop();
    // Sem prazo: mata o processo e espera ele sair (desinstalar apaga os arquivos logo depois).
    void stopNow();
    // O host deixou de valer (plugin desativado): nenhuma chamada do processo chega mais a ele.
    void detachHost();
    // nullptr até o token ser conferido.
    HostBridge *bridge() const { return m_bridge; }
    // Porta reservada para o servidor local do processo (permissão "localServer"); 0: nenhuma.
    int localServerPort() const { return m_localServerPort; }
    bool isReady() const;

signals:
    void ready();
    void output(const QByteArray &chunk);
    void ended(fourclip::PluginSession::End end);

private:
    void connectBridge(QLocalSocket *socket);
    void finish(End end);
    void processFinished(int exitCode);

    ExternalPluginSpec m_spec;
    plugin::PluginHost *m_host = nullptr;
    Timing m_timing;
    PluginChannel *m_channel = nullptr;
    PluginProcess *m_process = nullptr;
    ControllerLink *m_controllers = nullptr;
    QRemoteObjectHost *m_node = nullptr;
    HostBridge *m_bridge = nullptr;
    QPointer<QLocalSocket> m_socket;
    QTimer m_killTimer;
    QTimer m_handshakeTimer; // do início até o hello(): plugin que não se apresenta é derrubado
    int m_localServerPort = 0;
    bool m_stopRequested = false;
    bool m_finished = false;
};

} // namespace fourclip
