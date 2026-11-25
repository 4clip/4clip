#include "BibleClient.h"

#include "BibleLogging.h"
#include "PackageReader.h"

#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QRegularExpression>
#include <QTimer>

namespace fourclip::biblia {

namespace {

using plugincommon::ApiRequest;
using plugincommon::ApiResponse;

constexpr int HttpNotModified = 304, HttpBadRequest = 400, HttpNotFound = 404, HttpTooManyRequests = 429;
const QString VersionsPath = QStringLiteral("/api/v1/bible/versions");
const QByteArray ChecksumHeader = QByteArrayLiteral("X-Content-SHA256");

BibleError errorOf(const ApiResponse &response)
{
    if (!response.reachedServer())
        return BibleError::Network;
    if (response.status < HttpBadRequest)
        return BibleError::None;
    if (response.status == HttpNotFound)
        return BibleError::NotFound;
    if (response.status == HttpTooManyRequests)
        return BibleError::Throttled;
    return BibleError::Server;
}

std::optional<VersionInfo> versionFromJson(const QJsonObject &object)
{
    VersionInfo info;
    info.id = object.value(QLatin1String("id")).toString();
    info.name = object.value(QLatin1String("name")).toString();
    info.abbreviation = object.value(QLatin1String("abbreviation")).toString();
    info.language = object.value(QLatin1String("language")).toString();
    info.revision = object.value(QLatin1String("revision")).toString();
    info.partial = object.value(QLatin1String("coverage")).toString() == QLatin1String("partial");
    info.checksum = object.value(QLatin1String("checksum")).toString();
    if (!BibleClient::isValidId(info.id) || info.name.trimmed().isEmpty() || info.abbreviation.trimmed().isEmpty())
        return std::nullopt;
    return info;
}

// {"schema_version": 1, "data": [...]}; item fora do formato é ignorado (com log).
std::optional<QList<VersionInfo>> versionsOf(const QByteArray &body)
{
    const QJsonValue data = QJsonDocument::fromJson(body).object().value(QLatin1String("data"));
    if (!data.isArray())
        return std::nullopt;
    QList<VersionInfo> versions;
    for (const QJsonValue &item : data.toArray()) {
        if (std::optional<VersionInfo> info = versionFromJson(item.toObject()))
            versions.append(*info);
        else
            qCWarning(lcBiblia) << "versão da lista ignorada (fora do formato)";
    }
    return versions;
}

// ETag "abc" ou W/"abc" → abc.
QString unquoted(const QByteArray &etag)
{
    QByteArray value = etag.trimmed();
    if (value.startsWith("W/"))
        value = value.mid(2);
    if (value.size() >= 2 && value.startsWith('"') && value.endsWith('"'))
        value = value.mid(1, value.size() - 2);
    return QString::fromLatin1(value);
}

BibleError checkPackage(const QString &id, const ApiResponse &response, DownloadedPackage &out)
{
    if (response.body.size() > BibleClient::MaxPackageBytes)
        return BibleError::TooLarge;
    const QByteArray declared = response.header(ChecksumHeader).trimmed().toLower();
    const QByteArray actual = QCryptographicHash::hash(response.body, QCryptographicHash::Sha256).toHex();
    if (declared.isEmpty() || declared != actual)
        return BibleError::ChecksumMismatch;
    QString problem;
    std::optional<BiblePackage> package = PackageReader::read(response.body, &problem);
    if (!package || package->version().id != id) {
        qCWarning(lcBiblia) << "pacote recusado:" << id << problem;
        return BibleError::InvalidPackage;
    }
    out = {response.body, std::move(*package), QString::fromLatin1(actual), unquoted(response.header("ETag"))};
    return BibleError::None;
}

BibleResult<std::optional<DownloadedPackage>> packageResult(const QString &id, const ApiResponse &response)
{
    BibleResult<std::optional<DownloadedPackage>> result;
    result.error = errorOf(response);
    if (!result.ok() || response.status == HttpNotModified)
        return result;
    DownloadedPackage downloaded;
    result.error = checkPackage(id, response, downloaded);
    if (result.ok())
        result.value = std::move(downloaded);
    return result;
}

} // namespace

BibleClient::BibleClient(plugincommon::ApiTransport *transport, QObject *parent)
    : QObject(parent)
    , m_transport(transport)
{
    Q_ASSERT(m_transport);
}

bool BibleClient::isValidId(const QString &id)
{
    static const QRegularExpression Pattern(QStringLiteral("^[a-z0-9-]{1,64}$"));
    return Pattern.match(id).hasMatch();
}

void BibleClient::versions(const QObject *context, BibleCallback<QList<VersionInfo>> done)
{
    ApiRequest request;
    request.path = VersionsPath;
    m_transport->send(request, context, [done](const ApiResponse &response) {
        BibleResult<QList<VersionInfo>> result;
        result.error = errorOf(response);
        std::optional<QList<VersionInfo>> parsed = result.ok() ? versionsOf(response.body) : std::nullopt;
        if (parsed)
            result.value = std::move(*parsed);
        else if (result.ok())
            result.error = BibleError::InvalidPackage;
        if (!result.ok())
            qCWarning(lcBiblia) << "lista de versões falhou:" << response.status << response.networkError;
        done(result);
    });
}

void BibleClient::package(const QString &id, const QString &knownChecksum, const QObject *context,
    BibleCallback<std::optional<DownloadedPackage>> done)
{
    if (!isValidId(id)) {
        QTimer::singleShot(0, this, [guard = QPointer<const QObject>(context), done] {
            if (guard)
                done({std::nullopt, BibleError::NotFound});
        });
        return;
    }
    ApiRequest request;
    request.path = QStringLiteral("%1/%2/package").arg(VersionsPath, id);
    if (!knownChecksum.isEmpty())
        request.headers.append({QByteArrayLiteral("If-None-Match"), '"' + knownChecksum.toUtf8() + '"'});
    m_transport->send(request, context, [id, done](const ApiResponse &response) {
        const BibleResult<std::optional<DownloadedPackage>> result = packageResult(id, response);
        if (!result.ok())
            qCWarning(lcBiblia) << "download da versão falhou:" << id << response.status << response.networkError;
        done(result);
    });
}

} // namespace fourclip::biblia
