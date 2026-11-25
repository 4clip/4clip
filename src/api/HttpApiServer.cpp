#include "HttpApiServer.h"

#include "ApiSnapshots.h"
#include "ApiState.h"
#include "ApiTokenRegistry.h"
#include "Logging.h"

#include <QHttpServer>
#include <QHttpServerConfiguration>
#include <QHttpServerResponder>
#include <QHttpServerResponse>
#include <QTcpServer>
#include <QUrlQuery>

#include <optional>

namespace fourclip {

namespace {

const QString NameKey = QStringLiteral("name");
const QString TokenKey = QStringLiteral("token");
const QByteArray BearerScheme = QByteArrayLiteral("bearer");

// Formulários e muitos clientes HTTP escrevem espaço como "+"; o QUrlQuery não converte.
QUrlQuery formQuery(QString encoded)
{
    return QUrlQuery(encoded.replace(QLatin1Char('+'), QStringLiteral("%20")));
}

// Parâmetros da URL e, no POST, do corpo (formulário).
QUrlQuery parameters(const QHttpServerRequest &request)
{
    QUrlQuery query = formQuery(request.url().query(QUrl::FullyEncoded));
    if (request.method() == QHttpServerRequest::Method::Post) {
        const QUrlQuery body = formQuery(QString::fromUtf8(request.body()));
        for (const auto &[key, value] : body.queryItems(QUrl::FullyDecoded))
            query.addQueryItem(key, value);
    }
    return query;
}

// O esquema não diferencia maiúsculas (RFC 7235): "Bearer", "bearer", "BEARER". nullopt: não é Bearer.
std::optional<QByteArray> bearerToken(const QByteArray &header)
{
    const QByteArray trimmed = header.trimmed();
    const qsizetype space = trimmed.indexOf(' ');
    if (space < 0 || trimmed.left(space).compare(BearerScheme, Qt::CaseInsensitive) != 0)
        return std::nullopt;
    return trimmed.mid(space + 1).trimmed();
}

bool isGetOrPost(const QHttpServerRequest &request)
{
    return request.method() == QHttpServerRequest::Method::Get
        || request.method() == QHttpServerRequest::Method::Post;
}

ApiParams functionParams(const QUrlQuery &query)
{
    ApiParams params;
    for (const auto &[key, value] : query.queryItems(QUrl::FullyDecoded)) {
        const QString lower = key.toLower();
        if (lower != NameKey && lower != TokenKey)
            params.insert(lower, value);
    }
    return params;
}

QString valueOf(const QUrlQuery &query, const QString &key)
{
    for (const auto &[name, value] : query.queryItems(QUrl::FullyDecoded)) {
        if (name.compare(key, Qt::CaseInsensitive) == 0)
            return value;
    }
    return {};
}

QHttpServerResponse withHeader(QHttpServerResponse response, const QByteArray &name, const QByteArray &value)
{
    QHttpHeaders headers = response.headers();
    headers.append(name, value);
    response.setHeaders(std::move(headers));
    return response;
}

} // namespace

HttpApiServer::HttpApiServer(Parts parts, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
{
    Q_ASSERT(parts.functions && parts.state && parts.tokens);
}

HttpApiServer::~HttpApiServer() = default;

ListenOutcome HttpApiServer::listen(int port)
{
    close();
    auto server = std::make_unique<QHttpServer>();
    QHttpServerConfiguration configuration;
    configuration.setMaximumBodySize(MaxBodyBytes);
    server->setConfiguration(configuration);
    addRoutes(server.get());

    auto *tcp = new QTcpServer(server.get());
    const ListenOutcome outcome = listenOnAnyAddress(tcp, port);
    if (!outcome.ok())
        return outcome;
    if (!server->bind(tcp))
        return {ListenOutcome::Kind::Failed, tcp->errorString()};
    m_server = std::move(server);
    m_tcp = tcp;
    qCInfo(lcApi) << "HTTP da API na porta" << m_tcp->serverPort();
    return outcome;
}

void HttpApiServer::close()
{
    m_server.reset();
}

bool HttpApiServer::isListening() const
{
    return m_tcp && m_tcp->isListening();
}

int HttpApiServer::port() const
{
    return m_tcp ? m_tcp->serverPort() : 0;
}

void HttpApiServer::addRoutes(QHttpServer *server)
{
    // Rotas sem filtro de método: PUT, DELETE etc. recebem 405 em JSON, não um 404 confuso.
    const QHttpServerRequest::Methods methods = QHttpServerRequest::Method::AnyKnown;
    server->route(QStringLiteral("/api/v1/function"), methods, this, [this](const QHttpServerRequest &request) {
        return isGetOrPost(request) ? function(request) : methodNotAllowed();
    });
    server->route(QStringLiteral("/api/v1/state"), methods, this, [this](const QHttpServerRequest &request) {
        return isGetOrPost(request) ? state(request) : methodNotAllowed();
    });
    server->route(QStringLiteral("/api/v1/snapshot"), methods, this, [this](const QHttpServerRequest &request) {
        return request.method() == QHttpServerRequest::Method::Get ? snapshot(request) : getOnly();
    });
    server->setMissingHandler(this, [](const QHttpServerRequest &, QHttpServerResponder &responder) {
        responder.sendResponse(notFound());
    });
}

QHttpServerResponse HttpApiServer::function(const QHttpServerRequest &request)
{
    const std::optional<ApiGrant> grant = authorize(request);
    if (!grant)
        return unauthorized();
    const QUrlQuery query = parameters(request);
    const ApiResult result = m_parts.functions->execute(valueOf(query, NameKey), functionParams(query),
                                                        m_parts.tokens->permissions(grant->tokenId));
    using Status = QHttpServerResponse::StatusCode;
    if (result.isForbidden())
        return {result.toJson(), Status::Forbidden};
    return {result.toJson(), result.ok ? Status::Ok : Status::BadRequest};
}

QHttpServerResponse HttpApiServer::state(const QHttpServerRequest &request)
{
    if (std::optional<QHttpServerResponse> refusal = refuseUnlessReadable(request))
        return std::move(*refusal);
    return QHttpServerResponse(m_parts.state->state());
}

// Do cache do ApiSnapshots, sem esperar o motor: sem quadro ainda, 503 com Retry-After.
QHttpServerResponse HttpApiServer::snapshot(const QHttpServerRequest &request)
{
    if (std::optional<QHttpServerResponse> refusal = refuseUnlessReadable(request))
        return std::move(*refusal);
    if (!m_parts.snapshots)
        return notFound();
    const QUrlQuery query = parameters(request);
    const ApiSnapshots::Request wanted = m_parts.snapshots->parse(
        valueOf(query, QStringLiteral("target")), valueOf(query, QStringLiteral("input")), valueOf(query, QStringLiteral("w")));
    using Status = QHttpServerResponse::StatusCode;
    if (wanted.problem != ApiSnapshots::Request::Problem::None)
        return {ApiResult::failure(wanted.error).toJson(),
                wanted.problem == ApiSnapshots::Request::Problem::NotFound ? Status::NotFound : Status::BadRequest};
    const ApiSnapshots::Snapshot shot = m_parts.snapshots->take(wanted.key, wanted.width);
    if (shot.status == ApiSnapshots::Snapshot::Status::Ready)
        return withHeader(QHttpServerResponse("image/jpeg", shot.jpeg), "Cache-Control", "no-store");
    const bool pending = shot.status == ApiSnapshots::Snapshot::Status::Pending;
    const ApiResult refused = pending ? ApiResult::failure(tr("Ainda sem imagem deste alvo; tente de novo em instantes."))
                                      : ApiResult::notAvailable(tr("Este motor de vídeo não gera imagens."));
    QHttpServerResponse response(refused.toJson(), Status::ServiceUnavailable);
    return withHeader(std::move(response), "Retry-After", pending ? "1" : "30");
}

std::optional<QHttpServerResponse> HttpApiServer::refuseUnlessReadable(const QHttpServerRequest &request)
{
    const std::optional<ApiGrant> grant = authorize(request);
    if (!grant)
        return unauthorized();
    if (!m_parts.tokens->permissions(grant->tokenId).testFlag(ApiPermission::Read))
        return forbidden();
    return std::nullopt;
}

std::optional<ApiGrant> HttpApiServer::authorize(const QHttpServerRequest &request)
{
    const std::optional<QByteArray> bearer = bearerToken(request.value("Authorization"));
    const QString token = bearer ? QString::fromUtf8(*bearer) : valueOf(parameters(request), TokenKey);
    std::optional<ApiGrant> grant = m_parts.tokens->authenticate(token);
    if (grant)
        m_parts.tokens->markUsed(grant->tokenId);
    return grant;
}

QHttpServerResponse HttpApiServer::unauthorized()
{
    const ApiResult refused = ApiResult::failure(tr("Token de acesso ausente ou inválido."));
    return {refused.toJson(), QHttpServerResponse::StatusCode::Unauthorized};
}

QHttpServerResponse HttpApiServer::forbidden()
{
    const ApiResult refused = ApiResult::forbidden(tr("Este token não tem permissão de leitura."));
    return {refused.toJson(), QHttpServerResponse::StatusCode::Forbidden};
}

QHttpServerResponse HttpApiServer::notFound()
{
    const ApiResult missing = ApiResult::failure(tr("Endereço não encontrado."));
    return {missing.toJson(), QHttpServerResponse::StatusCode::NotFound};
}

QHttpServerResponse HttpApiServer::getOnly()
{
    const ApiResult refused = ApiResult::failure(tr("Use GET."));
    QHttpServerResponse response(refused.toJson(), QHttpServerResponse::StatusCode::MethodNotAllowed);
    return withHeader(std::move(response), "Allow", "GET");
}

QHttpServerResponse HttpApiServer::methodNotAllowed()
{
    const ApiResult refused = ApiResult::failure(tr("Use GET ou POST."));
    QHttpServerResponse response(refused.toJson(), QHttpServerResponse::StatusCode::MethodNotAllowed);
    QHttpHeaders headers = response.headers();
    headers.append(QHttpHeaders::WellKnownHeader::Allow, "GET, POST");
    response.setHeaders(std::move(headers));
    return response;
}

} // namespace fourclip
