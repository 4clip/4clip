#include "SigV4Signer.h"

#include <QCryptographicHash>
#include <QMessageAuthenticationCode>

#include <algorithm>
#include <utility>

namespace fourclip {

namespace {

constexpr const char *HexDigits = "0123456789ABCDEF";

bool isUnreserved(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_'
        || c == '.' || c == '~';
}

QByteArray hmac(const QByteArray &key, const QByteArray &message)
{
    return QMessageAuthenticationCode::hash(message, key, QCryptographicHash::Sha256);
}

// Nome em minúsculas; valor sem espaços nas pontas e com espaços seguidos reduzidos a um.
QPair<QByteArray, QByteArray> canonicalHeader(const QPair<QByteArray, QByteArray> &header)
{
    return {header.first.trimmed().toLower(), header.second.simplified()};
}

HttpHeaders sortedCanonicalHeaders(const HttpHeaders &headers)
{
    HttpHeaders sorted;
    sorted.reserve(headers.size());
    for (const auto &header : headers)
        sorted.append(canonicalHeader(header));
    std::stable_sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    return sorted;
}

bool hasHeader(const HttpHeaders &headers, const QByteArray &lowerName)
{
    return std::any_of(headers.cbegin(), headers.cend(),
        [&](const auto &header) { return header.first.trimmed().toLower() == lowerName; });
}

} // namespace

SigV4Signer::SigV4Signer(SigV4Credentials credentials)
    : m_credentials(std::move(credentials))
{ }

HttpHeaders SigV4Signer::sign(SigV4Request request, const QDateTime &time) const
{
    if (!hasHeader(request.headers, "host"))
        request.headers.append({"Host", hostHeader(request.url)});
    if (!hasHeader(request.headers, "x-amz-date"))
        request.headers.append({"x-amz-date", amzDate(time)});
    if (!hasHeader(request.headers, "x-amz-content-sha256"))
        request.headers.append({"x-amz-content-sha256", request.payloadHash});
    request.headers.append({"Authorization", authorization(request, time)});
    return request.headers;
}

QByteArray SigV4Signer::authorization(const SigV4Request &request, const QDateTime &time) const
{
    const QDateTime utc = time.toUTC();
    const QByteArray toSign = stringToSign(canonicalRequest(request), utc);
    const QByteArray signature = hmac(signingKey(utc.date()), toSign).toHex();
    return QByteArray(Algorithm) + " Credential=" + m_credentials.accessKey.toUtf8() + '/' + scope(utc.date())
        + ", SignedHeaders=" + signedHeaderNames(request.headers) + ", Signature=" + signature;
}

QByteArray SigV4Signer::canonicalRequest(const SigV4Request &request)
{
    QByteArray headerBlock;
    for (const auto &[name, value] : sortedCanonicalHeaders(request.headers))
        headerBlock += name + ':' + value + '\n';
    return request.method.toUpper() + '\n' + canonicalUri(request.url) + '\n' + canonicalQuery(request.url) + '\n'
        + headerBlock + '\n' + signedHeaderNames(request.headers) + '\n' + request.payloadHash;
}

QByteArray SigV4Signer::stringToSign(const QByteArray &canonical, const QDateTime &time) const
{
    const QDateTime utc = time.toUTC();
    return QByteArray(Algorithm) + '\n' + amzDate(utc) + '\n' + scope(utc.date()) + '\n' + sha256Hex(canonical);
}

QByteArray SigV4Signer::signingKey(const QDate &date) const
{
    const QByteArray dateKey = hmac("AWS4" + m_credentials.secretKey.toUtf8(), date.toString(u"yyyyMMdd").toLatin1());
    const QByteArray regionKey = hmac(dateKey, m_credentials.region.toUtf8());
    const QByteArray serviceKey = hmac(regionKey, m_credentials.service.toUtf8());
    return hmac(serviceKey, "aws4_request");
}

QByteArray SigV4Signer::encodePath(const QByteArray &utf8)
{
    return uriEncode(utf8, Slash::Keep);
}

QByteArray SigV4Signer::encodeQueryValue(const QByteArray &utf8)
{
    return uriEncode(utf8, Slash::Encode);
}

QByteArray SigV4Signer::uriEncode(const QByteArray &utf8, Slash slash)
{
    QByteArray encoded;
    encoded.reserve(utf8.size() * 3);
    for (const char c : utf8) {
        if (isUnreserved(c) || (slash == Slash::Keep && c == '/')) {
            encoded += c;
            continue;
        }
        const auto byte = static_cast<unsigned char>(c);
        encoded += '%';
        encoded += HexDigits[byte >> 4];
        encoded += HexDigits[byte & 0x0F];
    }
    return encoded;
}

QByteArray SigV4Signer::canonicalUri(const QUrl &url)
{
    const QByteArray path = QByteArray::fromPercentEncoding(url.path(QUrl::FullyEncoded).toLatin1());
    return path.isEmpty() ? QByteArrayLiteral("/") : encodePath(path);
}

QByteArray SigV4Signer::canonicalQuery(const QUrl &url)
{
    const QByteArray query = url.query(QUrl::FullyEncoded).toLatin1();
    if (query.isEmpty())
        return {};
    QList<QPair<QByteArray, QByteArray>> pairs;
    for (const QByteArray &part : query.split('&')) {
        const qsizetype equals = part.indexOf('=');
        const QByteArray name = QByteArray::fromPercentEncoding(equals < 0 ? part : part.left(equals));
        const QByteArray value = equals < 0 ? QByteArray() : QByteArray::fromPercentEncoding(part.mid(equals + 1));
        pairs.append({encodeQueryValue(name), encodeQueryValue(value)});
    }
    std::sort(pairs.begin(), pairs.end());
    QByteArrayList joined;
    for (const auto &[name, value] : std::as_const(pairs))
        joined.append(name + '=' + value);
    return joined.join('&');
}

QByteArray SigV4Signer::hostHeader(const QUrl &url)
{
    const int defaultPort = url.scheme() == u"https" ? 443 : 80;
    const QByteArray host = url.host(QUrl::FullyEncoded).toLatin1();
    return url.port() < 0 || url.port() == defaultPort ? host : host + ':' + QByteArray::number(url.port());
}

QByteArray SigV4Signer::amzDate(const QDateTime &time)
{
    return time.toUTC().toString(u"yyyyMMdd'T'HHmmss'Z'").toLatin1();
}

QByteArray SigV4Signer::sha256Hex(const QByteArray &data)
{
    return QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex();
}

QByteArray SigV4Signer::scope(const QDate &date) const
{
    return date.toString(u"yyyyMMdd").toLatin1() + '/' + m_credentials.region.toUtf8() + '/'
        + m_credentials.service.toUtf8() + "/aws4_request";
}

QByteArray SigV4Signer::signedHeaderNames(const HttpHeaders &headers)
{
    QByteArrayList names;
    for (const auto &header : sortedCanonicalHeaders(headers))
        names.append(header.first);
    return names.join(';');
}

} // namespace fourclip
