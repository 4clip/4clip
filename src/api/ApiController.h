#pragma once

#include "ApiAnnouncement.h"
#include "ApiChannel.h"
#include "ApiClientInfo.h"
#include "ApiFunctions.h"
#include "ApiProtocol.h"
#include "ApiServer.h"
#include "ApiSettings.h"
#include "ApiTargets.h"
#include "ApiToken.h"

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <memory>

class QSettings;

namespace fourclip {

class ApiClientModel;
class ApiPairing;
class ApiSnapshots;
class ApiState;
class ApiTokenRegistry;
class AudioModel;
class HttpApiServer;
class ObsWebSocketServer;
class PerformanceStats;
class SecretStore;
class ThumbnailHost;
class WebSocketApiServer;

// Configurações › API e WebSocket (App.api): liga e desliga os servidores WebSocket, HTTP e
// obs-websocket, guarda as portas no QSettings do computador, mostra o status, o endereço, o
// token (mascarado) e os clientes conectados. Porta ocupada vira status, nunca derruba o app.
//
// Cada servidor é um ApiChannel (ligar, porta, status, endereço). O obs-websocket aparece para o
// QML só como canal (obsWebSocket); o WebSocket e o HTTP mantêm as propriedades antigas, que só
// repassam ao canal. Por que a API pública passa de 20 membros: é a fachada da tela para o QML,
// e a maior parte são esses repasses e as constantes de porta. A lógica mora nas peças:
// ApiSettings (valores e validação), ApiChannel, ApiToken (cofre), os servidores, o
// ApiClientModel e o ApiFunctions/ApiState.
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

    // Servidor obs-websocket 5 (apps feitos para o OBS): ws://IP:porta, a senha é um token.
    Q_PROPERTY(fourclip::ApiChannel *obsWebSocket READ obsWebSocket CONSTANT)

    // O anúncio na rede (mDNS) foi aceito, mas o sistema não confirmou o registro: o app pode não
    // achar o 4clip em "Na rede" (macOS: permissão Rede local negada). O QR e o código seguem.
    Q_PROPERTY(bool announcementUnconfirmed READ announcementUnconfirmed NOTIFY announcementChanged)

    // IP deste computador na rede local (primeiro IPv4 que não é loopback).
    Q_PROPERTY(QString address READ address NOTIFY addressChanged)
    // "stk_Q7vL••••••••"; vazio enquanto não há token. O token inteiro só por token().
    Q_PROPERTY(QString maskedToken READ maskedToken NOTIFY tokenChanged)
    Q_PROPERTY(fourclip::ApiClientModel *clients READ clients CONSTANT)
    // Permissões por token: os tokens extras (tabela, criar, renomear, revogar).
    Q_PROPERTY(fourclip::ApiTokenRegistry *tokens READ tokens CONSTANT)
    // Parear app mobile: código de 6 dígitos.
    Q_PROPERTY(fourclip::ApiPairing *pairing READ pairing CONSTANT)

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
        AudioModel *audio = nullptr;       // opcional: entradas de áudio do obs-websocket
        PerformanceStats *stats = nullptr; // opcional: GetStats do obs-websocket
        // Opcionais: anúncio mDNS (_fourclip._tcp) com o WebSocket ligado, e o nome deste computador
        // (anúncio, QR do pareamento, hello e state). Sem anunciador, nada é anunciado.
        std::unique_ptr<ServiceAnnouncer> announcer = {};
        QString computerName = {};
        QString fourclipVersion = {};
        ThumbnailHost *thumbnails = nullptr; // opcional: sem ele, GET /api/v1/snapshot dá 404
    };

    explicit ApiController(Parts parts, QObject *parent = nullptr);
    ~ApiController() override;

    bool webSocketEnabled() const { return m_config.webSocketEnabled; }
    void setWebSocketEnabled(bool on);
    int webSocketPort() const { return m_config.webSocketPort; }
    void setWebSocketPort(int port);
    bool webSocketRunning() const;
    QString webSocketStatus() const;
    QString webSocketAddress() const;

    bool httpEnabled() const { return m_config.httpEnabled; }
    void setHttpEnabled(bool on);
    int httpPort() const { return m_config.httpPort; }
    void setHttpPort(int port);
    bool httpRunning() const;
    QString httpStatus() const;
    QString httpAddress() const;

    ApiChannel *obsWebSocket() const { return m_obsWebSocketChannel; }

    QString address() const { return m_address; }
    bool announcementUnconfirmed() const { return m_announcement.unconfirmed(); }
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
    // As funções por nome, sem token: o assistente de IA chama por aqui, com as permissões dele.
    ApiFunctions *functions() { return &m_functions; }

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
    void announcementChanged();

private:
    ApiChannel *makeChannel(const ApiChannel::Spec &spec);
    QList<ApiChannel *> channels() const;
    void connectServers();
    void apply(const ApiSettings &next);
    void retryBlocked();
    bool ensureToken();
    void save() const;
    static ApiSettings load(QSettings *settings);
    static QString findAddress();
    // IP, portas ligadas e nome mudaram: avisa o pareamento (QR), o state e o anúncio mDNS.
    void updateEndpoint();

    QSettings *m_settings = nullptr;
    ApiSettings m_config;
    ApiToken m_token;
    ApiFunctions m_functions;
    ApiState *m_state = nullptr;
    ApiProtocol m_protocol;
    ApiClientModel *m_clients = nullptr;
    ApiTokenRegistry *m_tokens = nullptr;
    ApiPairing *m_pairing = nullptr;
    ApiSnapshots *m_snapshots = nullptr;
    ApiClientIds m_clientIds; // ids únicos entre o WebSocket e o obs-websocket
    WebSocketApiServer *m_webSocket = nullptr;
    HttpApiServer *m_http = nullptr;
    ObsWebSocketServer *m_obsWebSocket = nullptr;
    QString m_address;
    QString m_computerName;
    ApiAnnouncement m_announcement;
    ApiChannel *m_webSocketChannel = nullptr;
    ApiChannel *m_httpChannel = nullptr;
    ApiChannel *m_obsWebSocketChannel = nullptr;
};

} // namespace fourclip
