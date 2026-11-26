#include "HttpLicenseServer.h"

#include "Logging.h"

#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

namespace fourclip {

namespace {

constexpr int TimeoutMs = 15000;
constexpr int StatusOk = 200;
constexpr int StatusCreated = 201;
constexpr int StatusNoContent = 204;
constexpr int StatusBadRequest = 400;
constexpr int StatusUnauthorized = 401;
constexpr int StatusForbidden = 403;
constexpr int StatusConflict = 409;

QJsonObject machineJson(const MachineIdentity &machine)
{
    return {{QStringLiteral("machine_id"), machine.fingerprint},
            {QStringLiteral("machine_name"), machine.name.left(100)},
            {QStringLiteral("app_version"), machine.appVersion}};
}

QString text(const QJsonObject &json, const char *key)
{
    return json.value(QLatin1String(key)).toString();
}

LicenseReply licensed(const QJsonObject &body)
{
    LicenseReply reply;
    reply.kind = LicenseReply::Kind::Licensed;
    reply.license = text(body, "license").toLatin1();
    reply.trialUsed = text(body, "reason") == QLatin1String("trial_used");
    reply.accountName = text(body.value(QLatin1String("account")).toObject(), "name");
    reply.accountEmail = text(body.value(QLatin1String("account")).toObject(), "email");
    reply.subscriptionUrl = text(body, "subscription_url");
    return reply;
}

LicenseReply conflict(const QJsonObject &body)
{
    LicenseReply reply;
    if (text(body, "error") == QLatin1String("release_limit")) {
        reply.kind = LicenseReply::Kind::ReleaseLimit;
        reply.nextReleaseAt = QDateTime::fromString(text(body, "next_release_at"), Qt::ISODate);
        return reply;
    }
    reply.kind = LicenseReply::Kind::MachineLimit;
    reply.otherMachine = text(body.value(QLatin1String("active_machine")).toObject(), "name");
    reply.releasesLeft = body.value(QLatin1String("releases_left")).toInt();
    return reply;
}

LicenseReply licenseReplyFor(int status, const QJsonObject &body)
{
    switch (status) {
    case StatusOk: return licensed(body);
    case StatusConflict: return conflict(body);
    case StatusUnauthorized:
    case StatusForbidden: return LicenseReply::of(LicenseReply::Kind::Unauthorized);
    default: return {};
    }
}

DevicePollReply::Status pollStatusOf(const QString &error)
{
    using Status = DevicePollReply::Status;
    if (error == QLatin1String("authorization_pending"))
        return Status::Pending;
    if (error == QLatin1String("slow_down"))
        return Status::SlowDown;
    if (error == QLatin1String("access_denied"))
        return Status::Denied;
    return error == QLatin1String("expired_token") ? Status::Expired : Status::Failed;
}

} // namespace

HttpLicenseServer::HttpLicenseServer(QNetworkAccessManager *network, QUrl base, QObject *parent)
    : QObject(parent), m_network(network), m_base(std::move(base))
{
}

QUrl HttpLicenseServer::configuredBase()
{
    const QString fromEnvironment = qEnvironmentVariable("FOURCLIP_LICENSE_SERVER");
    if (!fromEnvironment.isEmpty())
        return QUrl(fromEnvironment);
#ifdef FOURCLIP_LICENSE_SERVER_URL
    return QUrl(QStringLiteral(FOURCLIP_LICENSE_SERVER_URL));
#else
    return {};
#endif
}

void HttpLicenseServer::requestLicense(const QString &token, const MachineIdentity &machine,
                                       Callback<LicenseReply> done)
{
    postLicense(QStringLiteral("/api/v1/license"), token, machine, std::move(done));
}

void HttpLicenseServer::moveLicenseHere(const QString &token, const MachineIdentity &machine,
                                        Callback<LicenseReply> done)
{
    postLicense(QStringLiteral("/api/v1/license/replace"), token, machine, std::move(done));
}

void HttpLicenseServer::postLicense(const QString &path, const QString &token, const MachineIdentity &machine,
                                    Callback<LicenseReply> done)
{
    send("POST", path, token, machineJson(machine),
         [done](int status, const QJsonObject &body) { done(licenseReplyFor(status, body)); });
}

void HttpLicenseServer::releaseMachine(const QString &token, const QString &fingerprint, Callback<ReleaseReply> done)
{
    const QJsonObject body{{QStringLiteral("machine_id"), fingerprint}};
    send("DELETE", QStringLiteral("/api/v1/machines/current"), token, body, [done](int status, const QJsonObject &json) {
        const LicenseReply limit = conflict(json);
        switch (status) {
        case StatusNoContent: done(ReleaseReply::of(ReleaseReply::Kind::Released)); return;
        case StatusConflict: done(ReleaseReply::of(ReleaseReply::Kind::ReleaseLimit, limit.nextReleaseAt)); return;
        case StatusUnauthorized:
        case StatusForbidden: done(ReleaseReply::of(ReleaseReply::Kind::Unauthorized)); return;
        default: done({}); return;
        }
    });
}

void HttpLicenseServer::revokeToken(const QString &token)
{
    send("DELETE", QStringLiteral("/api/v1/tokens/current"), token, {}, [](int, const QJsonObject &) {});
}

void HttpLicenseServer::startDeviceLogin(const QString &deviceName, Callback<DeviceCodeReply> done)
{
    const QJsonObject body{{QStringLiteral("device_name"), deviceName.left(100)}};
    send("POST", QStringLiteral("/api/v1/device-codes"), {}, body, [done](int status, const QJsonObject &json) {
        DeviceCodeReply reply;
        reply.ok = status == StatusCreated && !text(json, "device_code").isEmpty();
        reply.deviceCode = text(json, "device_code");
        reply.userCode = text(json, "user_code");
        reply.verificationUrl = text(json, "verification_uri_complete");
        reply.expiresInSecs = json.value(QLatin1String("expires_in")).toInt();
        reply.intervalSecs = json.value(QLatin1String("interval")).toInt(5);
        done(reply);
    });
}

void HttpLicenseServer::pollDeviceLogin(const QString &deviceCode, Callback<DevicePollReply> done)
{
    const QJsonObject body{{QStringLiteral("device_code"), deviceCode}};
    postForToken(QStringLiteral("/api/v1/device-codes/token"), body, std::move(done));
}

void HttpLicenseServer::redeemSignInLink(const QString &code, const QString &deviceName, Callback<DevicePollReply> done)
{
    const QJsonObject body{{QStringLiteral("code"), code}, {QStringLiteral("device_name"), deviceName.left(100)}};
    postForToken(QStringLiteral("/api/v1/sign-in-links/token"), body, std::move(done));
}

// Mesma resposta nos dois logins: 200 com o token ou 400 com o erro do RFC 8628.
void HttpLicenseServer::postForToken(const QString &path, const QJsonObject &body, Callback<DevicePollReply> done)
{
    send("POST", path, {}, body, [done](int status, const QJsonObject &json) {
        if (status == StatusOk)
            done(DevicePollReply::of(DevicePollReply::Status::Approved, text(json, "token")));
        else
            done(DevicePollReply::of(status == StatusBadRequest ? pollStatusOf(text(json, "error"))
                                                               : DevicePollReply::Status::Failed));
    });
}

void HttpLicenseServer::send(const QByteArray &verb, const QString &path, const QString &token,
                             const QJsonObject &body, JsonHandler handler)
{
    QNetworkRequest request(m_base.resolved(QUrl(path)));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QByteArrayLiteral("application/json"));
    request.setRawHeader("Accept", "application/json");
    if (!token.isEmpty())
        request.setRawHeader("Authorization", "Bearer " + token.toUtf8());
    request.setTransferTimeout(TimeoutMs);
    QNetworkReply *reply = m_network->sendCustomRequest(request, verb, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [reply, handler]() {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 0)
            qCInfo(lcLicense) << "servidor de licenças indisponível:" << reply->errorString();
        handler(status, QJsonDocument::fromJson(reply->readAll()).object());
    });
}

} // namespace fourclip
