#include "MeuHinarioClient.h"

#include "ApiJson.h"
#include "ImageFormat.h"
#include "LibraryLogging.h"

#include <QHash>
#include <QJsonDocument>

namespace fourclip::meuhinario {

namespace {

constexpr int HttpOk = 200, HttpNotModified = 304, HttpBadRequest = 400, HttpUnauthorized = 401;
constexpr int HttpForbidden = 403, HttpNotFound = 404, HttpServerError = 500;
const QString ClientName = QStringLiteral("4clip");

ApiError errorOf(const ApiResponse &response)
{
    if (!response.reachedServer())
        return ApiError::Network;
    if (response.status < HttpBadRequest)
        return ApiError::None;
    if (response.status >= HttpServerError)
        return ApiError::Server;
    switch (response.status) {
    case HttpUnauthorized: return ApiError::SessionExpired;
    case HttpForbidden: return ApiError::Forbidden;
    case HttpNotFound: return ApiError::NotFound;
    default: return ApiError::Rejected;
    }
}

std::optional<QJsonObject> objectOf(const QByteArray &body)
{
    const QJsonDocument document = QJsonDocument::fromJson(body);
    if (!document.isObject())
        return std::nullopt;
    return document.object();
}

// Respostas no formato {data: ...} do Laravel.
std::optional<QJsonValue> dataOf(const ApiResponse &response)
{
    const auto object = objectOf(response.body);
    if (!object || !object->contains(QLatin1String("data")))
        return std::nullopt;
    return object->value(QLatin1String("data"));
}

template<typename T>
std::optional<QList<T>> listOf(const ApiResponse &response, const std::function<T(const QJsonObject &)> &parse)
{
    const auto data = dataOf(response);
    if (!data || !data->isArray())
        return std::nullopt;
    return ApiJson::listFromJson<T>(data->toArray(), parse);
}

std::optional<DevicePoll::Status> pollStatusOf(const QByteArray &body)
{
    static const QHash<QString, DevicePoll::Status> Statuses{
        {QStringLiteral("authorization_pending"), DevicePoll::Status::Pending},
        {QStringLiteral("slow_down"), DevicePoll::Status::SlowDown},
        {QStringLiteral("expired_token"), DevicePoll::Status::Expired},
        {QStringLiteral("access_denied"), DevicePoll::Status::Denied},
    };
    const QString error = objectOf(body).value_or(QJsonObject()).value(QLatin1String("error")).toString();
    const auto found = Statuses.constFind(error);
    return found == Statuses.cend() ? std::nullopt : std::optional(*found);
}

ApiRequest requestFor(HttpMethod method, const QString &path)
{
    ApiRequest request;
    request.method = method;
    request.path = path;
    return request;
}

QByteArray jsonBody(const QJsonObject &object)
{
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

} // namespace

MeuHinarioClient::MeuHinarioClient(ApiTransport *transport, QObject *parent)
    : QObject(parent)
    , m_transport(transport)
{
    Q_ASSERT(m_transport);
}

void MeuHinarioClient::setToken(const QString &token)
{
    m_token = token;
}

template<typename T>
void MeuHinarioClient::call(const ApiRequest &request, const QObject *context, Parser<T> parse, ApiCallback<T> done)
{
    const QPointer<MeuHinarioClient> self(this);
    m_transport->send(request, context, [self, parse, done, route = routeOf(request)](const ApiResponse &response) {
        ApiResult<T> result;
        result.error = errorOf(response);
        if (result.ok()) {
            std::optional<T> value = parse(response);
            if (value)
                result.value = std::move(*value);
            else
                result.error = ApiError::InvalidResponse;
        }
        if (!result.ok())
            qCWarning(lcMeuHinario) << route << "falhou:" << response.status << response.networkError;
        if (self)
            self->reportSession(result.error);
        done(result);
    });
}

ApiRequest MeuHinarioClient::authorized(HttpMethod method, const QString &path) const
{
    ApiRequest request = requestFor(method, path);
    request.bearerToken = m_token;
    return request;
}

void MeuHinarioClient::reportSession(ApiError error)
{
    if (error == ApiError::SessionExpired)
        emit sessionExpired();
}

void MeuHinarioClient::requestDeviceCode(const QString &deviceName, const QObject *context,
    ApiCallback<DeviceCode> done)
{
    ApiRequest request = requestFor(HttpMethod::Post, QStringLiteral("/api/v1/device-codes"));
    // "client": o site sabe que o pedido veio do 4clip e, ao autorizar, devolve a pessoa a ele.
    request.jsonBody = jsonBody({{QStringLiteral("device_name"), deviceName}, {QStringLiteral("client"), ClientName}});
    call<DeviceCode>(request, context, [](const ApiResponse &response) -> std::optional<DeviceCode> {
        const DeviceCode code = ApiJson::deviceCodeFromJson(objectOf(response.body).value_or(QJsonObject()));
        if (code.deviceCode.isEmpty() || code.userCode.isEmpty())
            return std::nullopt;
        return code;
    }, std::move(done));
}

void MeuHinarioClient::pollDeviceToken(const QString &deviceCode, const QObject *context,
    ApiCallback<DevicePoll> done)
{
    ApiRequest request = requestFor(HttpMethod::Post, QStringLiteral("/api/v1/device-codes/token"));
    request.jsonBody = jsonBody({{QStringLiteral("device_code"), deviceCode}});
    // 400 com `error` conhecido não é falha: é a resposta normal enquanto o usuário não aprova.
    m_transport->send(request, context, [done](const ApiResponse &response) {
        ApiResult<DevicePoll> result;
        const auto status = response.status == HttpBadRequest ? pollStatusOf(response.body) : std::nullopt;
        if (status) {
            result.value.status = *status;
        } else if (result.error = errorOf(response); result.ok()) {
            result.value.grant = ApiJson::deviceGrantFromJson(objectOf(response.body).value_or(QJsonObject()));
            result.value.status = DevicePoll::Status::Granted;
            if (result.value.grant.token.isEmpty())
                result.error = ApiError::InvalidResponse;
        }
        done(result);
    });
}

void MeuHinarioClient::logout(const QObject *context, ApiCallback<NoContent> done)
{
    const ApiRequest request = authorized(HttpMethod::Delete, QStringLiteral("/api/v1/tokens/current"));
    m_token.clear();
    call<NoContent>(request, context, [](const ApiResponse &) { return std::optional(NoContent{}); },
        std::move(done));
}

void MeuHinarioClient::hymnals(const QObject *context, ApiCallback<QList<Hymnal>> done)
{
    call<QList<Hymnal>>(authorized(HttpMethod::Get, QStringLiteral("/api/v1/hymnals")), context,
        [](const ApiResponse &response) { return listOf<Hymnal>(response, ApiJson::hymnalFromJson); },
        std::move(done));
}

void MeuHinarioClient::hymns(const HymnQuery &query, const QObject *context, ApiCallback<HymnPage> done)
{
    ApiRequest request = authorized(HttpMethod::Get, QStringLiteral("/api/v1/hymns"));
    if (!query.text.trimmed().isEmpty())
        request.query.addQueryItem(QStringLiteral("q"), query.text.trimmed());
    if (query.hymnalId > 0)
        request.query.addQueryItem(QStringLiteral("hymnal"), QString::number(query.hymnalId));
    if (query.favoritesOnly)
        request.query.addQueryItem(QStringLiteral("favorites"), QStringLiteral("1"));
    request.query.addQueryItem(QStringLiteral("page"), QString::number(qMax(1, query.page)));
    call<HymnPage>(request, context, [](const ApiResponse &response) -> std::optional<HymnPage> {
        const auto object = objectOf(response.body);
        if (!object || !object->value(QLatin1String("data")).isArray())
            return std::nullopt;
        return ApiJson::hymnPageFromJson(*object);
    }, std::move(done));
}

void MeuHinarioClient::hymn(int hymnId, const QObject *context, ApiCallback<Hymn> done)
{
    const QString path = QStringLiteral("/api/v1/hymns/%1").arg(hymnId);
    call<Hymn>(authorized(HttpMethod::Get, path), context, [](const ApiResponse &response) -> std::optional<Hymn> {
        const Hymn hymn = ApiJson::hymnFromJson(dataOf(response).value_or(QJsonValue()).toObject());
        return hymn.id > 0 ? std::optional(hymn) : std::nullopt;
    }, std::move(done));
}

void MeuHinarioClient::hymnalPackage(int hymnalId, const QString &knownChecksum, const QObject *context,
    ApiCallback<std::optional<HymnalPackage>> done)
{
    ApiRequest request = authorized(HttpMethod::Get, QStringLiteral("/api/v1/hymnals/%1/package").arg(hymnalId));
    if (!knownChecksum.isEmpty())
        request.headers.append({QByteArrayLiteral("If-None-Match"), '"' + knownChecksum.toUtf8() + '"'});
    using Package = std::optional<HymnalPackage>;
    call<Package>(request, context, [](const ApiResponse &response) -> std::optional<Package> {
        if (response.status == HttpNotModified)
            return Package();
        const HymnalPackage package = ApiJson::packageFromJson(dataOf(response).value_or(QJsonValue()).toObject());
        return package.hymnal.id > 0 ? std::optional(Package(package)) : std::nullopt;
    }, std::move(done));
}

void MeuHinarioClient::presentationSettings(const QObject *context, ApiCallback<QList<PresentationSetting>> done)
{
    call<QList<PresentationSetting>>(authorized(HttpMethod::Get, QStringLiteral("/api/v1/presentation-settings")),
        context,
        [](const ApiResponse &response) {
            return listOf<PresentationSetting>(response, ApiJson::settingFromJson);
        },
        std::move(done));
}

void MeuHinarioClient::settingImage(int settingId, const QObject *context, ApiCallback<BackgroundImage> done)
{
    const QString path = QStringLiteral("/api/v1/presentation-settings/%1/image").arg(settingId);
    call<BackgroundImage>(authorized(HttpMethod::Get, path), context,
        [](const ApiResponse &response) -> std::optional<BackgroundImage> {
            const QString extension = ImageFormat::extensionOf(response.body);
            if (response.status != HttpOk || extension.isEmpty())
                return std::nullopt;
            return BackgroundImage{response.body, extension};
        },
        std::move(done));
}

} // namespace fourclip::meuhinario
