#include "ApiPairingLink.h"

#include "QrCodewords.h"

#include <QHostAddress>
#include <QUrl>

namespace fourclip::ApiPairingLink {

namespace {

QString encoded(const QString &value)
{
    return QString::fromLatin1(QUrl::toPercentEncoding(value));
}

// `name` vazio: sem o parâmetro.
QString linkWith(const ApiEndpoint &endpoint, const QString &code, const QString &name)
{
    QString link = QStringLiteral("fourclip://pair?host=%1&port=%2&code=%3")
                       .arg(encoded(endpoint.host))
                       .arg(endpoint.webSocketPort)
                       .arg(code);
    if (!name.isEmpty())
        link += QStringLiteral("&name=") + encoded(name);
    if (endpoint.httpPort > 0)
        link += QStringLiteral("&http=%1").arg(endpoint.httpPort);
    return link;
}

bool fitsInQr(const QString &link)
{
    return QrCodewords::versionFor(link.toUtf8().size()) != 0;
}

} // namespace

QString build(const ApiEndpoint &endpoint, const QString &code)
{
    if (endpoint.host.isEmpty() || endpoint.webSocketPort <= 0 || code.isEmpty())
        return {};
    if (QHostAddress(endpoint.host).isLoopback()) // sem rede: o celular tentaria o próprio aparelho
        return {};
    const QString full = linkWith(endpoint, code, endpoint.name);
    return fitsInQr(full) ? full : linkWith(endpoint, code, {});
}

} // namespace fourclip::ApiPairingLink
