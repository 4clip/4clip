#pragma once

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QString>
#include <QUrlQuery>

#include <functional>
#include <utility>

// Porta de rede dos plugins: um pedido HTTP vira uma resposta, sempre de forma assíncrona.
// NetworkTransport fala com o servidor de verdade; nos testes, FakeTransport responde de uma
// fila. Quem interpreta status e corpo é o cliente de cada plugin (ex. MeuHinarioClient), não o
// transporte.
namespace fourclip::plugincommon {

enum class HttpMethod { Get, Post, Delete };

struct ApiRequest
{
    HttpMethod method = HttpMethod::Get;
    QString path; // a partir da raiz do servidor, ex. "/api/v1/hymnals"
    QUrlQuery query;
    QByteArray jsonBody; // só em POST; enviado com Content-Type application/json
    QString bearerToken; // vazio = sem Authorization
    QList<std::pair<QByteArray, QByteArray>> headers; // cabeçalhos extras (ex. If-None-Match)
};

struct ApiResponse
{
    int status = 0; // 0 quando não houve resposta HTTP
    QByteArray body;
    QByteArray contentType;
    QString networkError; // preenchido só quando o servidor não respondeu (sem internet, timeout)
    // Cabeçalhos da resposta (ex. ETag, X-Content-SHA256). No fim do struct: os testes montam
    // ApiResponse por inicialização agregada com os quatro campos de cima.
    QList<std::pair<QByteArray, QByteArray>> headers;

    bool reachedServer() const { return status > 0; }
    // Valor do cabeçalho `name`, sem diferenciar maiúsculas; vazio se não veio.
    QByteArray header(const QByteArray &name) const;
};

using TransportCallback = std::function<void(const ApiResponse &)>;

class ApiTransport
{
public:
    virtual ~ApiTransport() = default;

    // Envia o pedido e chama `done` uma única vez, na thread de quem chamou e nunca dentro de
    // send(). Se `context` for destruído antes da resposta, `done` não é chamado.
    virtual void send(const ApiRequest &request, const QObject *context, TransportCallback done) = 0;
};

// "GET /api/v1/hymnals": identificação do pedido para logs e para o FakeTransport.
QString routeOf(const ApiRequest &request);

} // namespace fourclip::plugincommon
