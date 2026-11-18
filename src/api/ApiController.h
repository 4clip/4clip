#pragma once

#include "ApiFunctions.h"
#include "ApiProtocol.h"
#include "ApiServer.h"
#include "ApiSettings.h"
#include "ApiTargets.h"
#include "ApiToken.h"

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class QSettings;

namespace take {

class ApiClientModel;
class ApiPairing;
class ApiState;
class ApiTokenRegistry;
class HttpApiServer;
class SecretStore;
class WebSocketApiServer;

// Configurações › API e WebSocket (App.api): liga e desliga os servidores WebSocket e HTTP,
// guarda as portas no QSettings do computador, mostra o status, o endereço, o token (mascarado)
// e os clientes conectados. Porta ocupada vira status, nunca derruba o app.
//
// Por que a API pública passa de 20 membros: é a fachada da tela para o QML, e a maior parte são
// leitores e setters de Q_PROPERTY (dois canais iguais, mais as constantes de porta). A lógica
// mora nas peças: ApiSettings (valores e validação), ApiToken (cofre), os servidores, o
// ApiClientModel e o ApiFunctions/ApiState. Se a tela ganhar mais um canal (obs-websocket, etapa
// 5b), o Channel abaixo vira classe própria em vez de mais propriedades aqui.
class ApiController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("ApiClientModel.h")
    Q_MOC_INCLUDE("ApiPairing.h")
    Q_MOC_INCLUDE("ApiTokenRegistry.h")

    Q_PROPERTY(bool webSocketEnabled READ webSocketEnabled WRITE setWebSocketEnabled NOTIFY settingsChanged)
    Q_PROPERTY(int webSocketPort READ webSocketPort WRITE setWebSocketPort NOTIFY settingsChanged)
    Q_PROPERTY(bool webSocketRunning READ webSocketRunning NOTIFY webSocketStatusChanged)
    // "Ligado", "Ligado · 2 conectados", "Porta 4600 em uso", "Desligado"
    Q_PROPERTY(QString webSocketStatus READ webSocketStatus NOTIFY webSocketStatusChanged)
    Q_PROPERTY(QString webSocketAddress READ webSocketAddress NOTIFY addressChanged) // ws://IP:porta

    Q_PROPERTY(bool httpEnabled READ httpEnabled WRITE setHttpEnabled NOTIFY settingsChanged)
    Q_PROPERTY(int httpPort READ httpPort WRITE setHttpPort NOTIFY settingsChanged)
    Q_PROPERTY(bool httpRunning READ httpRunning NOTIFY httpStatusChanged)
    Q_PROPERTY(QString httpStatus READ httpStatus NOTIFY httpStatusChanged)
    Q_PROPERTY(QString httpAddress READ httpAddress NOTIFY addressChanged) // http://IP:porta/api/v1

    // IP deste computador na rede local (primeiro IPv4 que não é loopback).
    Q_PROPERTY(QString address READ address NOTIFY addressChanged)
    // "stk_Q7vL••••••••"; vazio enquanto não há token. O token inteiro só por token().
    Q_PROPERTY(QString maskedToken READ maskedToken NOTIFY tokenChanged)
    Q_PROPERTY(take::ApiClientModel *clients READ clients CONSTANT)
    // Permissões por token: os tokens extras (tabela, criar, renomear, revogar).
    Q_PROPERTY(take::ApiTokenRegistry *tokens READ tokens CONSTANT)
    // Parear app mobile: código de 6 dígitos.
    Q_PROPERTY(take::ApiPairing *pairing READ pairing CONSTANT)

    Q_PROPERTY(int defaultWebSocketPort READ defaultWebSocketPort CONSTANT)
    Q_PROPERTY(int defaultHttpPort READ defaultHttpPort CONSTANT)
    Q_PROPERTY(int minPort READ minPort CONSTANT)
    Q_PROPERTY(int maxPort READ maxPort CONSTANT)

public:
    struct Parts
    {
        QSettings *settings = nullptr;
        SecretStore *secrets = nullptr;
        ApiTargets targets;
    };

    explicit ApiController(Parts parts, QObject *parent = nullptr);
    ~ApiController() override;

    bool webSocketEnabled() const { return m_config.webSocketEnabled; }
    void setWebSocketEnabled(bool on);
    int webSocketPort() const { return m_config.webSocketPort; }
    void setWebSocketPort(int port);
    bool webSocketRunning() const { return m_webSocketChannel.running; }
    QString webSocketStatus() const { return m_webSocketChannel.status; }
    QString webSocketAddress() const;

    bool httpEnabled() const { return m_config.httpEnabled; }
    void setHttpEnabled(bool on);
    int httpPort() const { return m_config.httpPort; }
    void setHttpPort(int port);
    bool httpRunning() const { return m_httpChannel.running; }
    QString httpStatus() const { return m_httpChannel.status; }
    QString httpAddress() const;

    QString address() const { return m_address; }
    QString maskedToken() const { return m_token.masked(); }
    ApiClientModel *clients() const { return m_clients; }
    ApiTokenRegistry *tokens() const { return m_tokens; }
    ApiPairing *pairing() const { return m_pairing; }

    static int defaultWebSocketPort() { return ApiSettings::DefaultWebSocketPort; }
    static int defaultHttpPort() { return ApiSettings::DefaultHttpPort; }
    static int minPort() { return ApiSettings::MinPort; }
    static int maxPort() { return ApiSettings::MaxPort; }

    const ApiSettings &settings() const { return m_config; }
    // Estado e eventos do switcher (os webhooks também os usam: uma detecção de mudança só).
    ApiState *state() const { return m_state; }

    // O token inteiro, para mostrar ou copiar. Só lê: vazio enquanto nenhum servidor ligou
    // (ou "Gerar novo" não foi usado).
    Q_INVOKABLE QString token() const { return m_token.value(); }
    // Token principal novo: quem entrou com ele sai e precisa do novo (os tokens extras seguem).
    Q_INVOKABLE void regenerateToken();
    Q_INVOKABLE void disconnectClient(int clientId);
    // Portas padrão e servidores desligados.
    Q_INVOKABLE void restoreDefaults();
    // Relê o IP (a rede pode ter mudado com o app aberto).
    Q_INVOKABLE void refreshAddress();

    // O idioma mudou: os status são texto traduzido.
    void retranslate();

signals:
    void settingsChanged();
    void webSocketStatusChanged();
    void httpStatusChanged();
    void addressChanged();
    void tokenChanged();

private:
    // Um servidor e o que a tela mostra dele.
    struct Channel
    {
        ApiServer *server = nullptr;
        bool ApiSettings::*enabled = nullptr;
        int ApiSettings::*port = nullptr;
        void (ApiController::*changed)() = nullptr;
        ListenOutcome outcome;
        bool running = false;
        QString status;
    };

    void apply(const ApiSettings &next);
    void restart(Channel &channel);
    void retryBlocked();
    bool portTakenByOther(int ApiSettings::*port, int value) const;
    void updateStatus(Channel &channel);
    QString statusText(const Channel &channel) const;
    bool ensureToken();
    void save() const;
    static ApiSettings load(QSettings *settings);
    static QString findAddress();

    QSettings *m_settings = nullptr;
    ApiSettings m_config;
    ApiToken m_token;
    ApiFunctions m_functions;
    ApiState *m_state = nullptr;
    ApiProtocol m_protocol;
    ApiClientModel *m_clients = nullptr;
    ApiTokenRegistry *m_tokens = nullptr;
    ApiPairing *m_pairing = nullptr;
    WebSocketApiServer *m_webSocket = nullptr;
    HttpApiServer *m_http = nullptr;
    Channel m_webSocketChannel;
    Channel m_httpChannel;
    QString m_address;
};

} // namespace take
