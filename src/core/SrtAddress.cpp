#include "SrtAddress.h"

#include <QUrl>
#include <QUrlQuery>

namespace fourclip::SrtAddress {

namespace {

const QString StreamIdKey = QStringLiteral("streamid");
const QString ModeKey = QStringLiteral("mode");
const QString AnyInterface = QStringLiteral("0.0.0.0");

// Montado como texto (e não com QUrl::setHost): o operador digita o servidor aos poucos
// ("192.168.") e o endereço não pode sumir no meio.
QString build(const QString &host, int port, const QString &query)
{
    QString url = QStringLiteral("srt://") + host;
    if (port > 0)
        url += QStringLiteral(":%1").arg(port);
    if (!query.isEmpty())
        url += QLatin1Char('?') + query;
    return url;
}

QString queryOf(const QUrl &url)
{
    return url.query(QUrl::FullyEncoded);
}

} // namespace

QString withPort(const QString &url, int port)
{
    const QUrl parsed(url);
    return build(parsed.host(), port, queryOf(parsed));
}

QString withHost(const QString &url, const QString &hostText)
{
    const QUrl parsed(url);
    QString host = hostText.trimmed();
    int port = parsed.port();
    const qsizetype colon = host.indexOf(QLatin1Char(':'));
    if (colon >= 0 && host.count(QLatin1Char(':')) == 1) { // "servidor:porta" (IPv6 fica de fora)
        bool ok = false;
        const int typed = host.mid(colon + 1).toInt(&ok);
        if (ok)
            port = typed;
        host.truncate(colon);
    }
    return build(host, port, queryOf(parsed));
}

QString forMode(const QString &url, StreamSource::SrtMode mode)
{
    const QUrl parsed(url);
    const QString host = mode == StreamSource::SrtMode::Listener ? AnyInterface : QString();
    return build(host, parsed.port(), queryOf(parsed));
}

bool isAnyInterface(const QString &host)
{
    return host.isEmpty() || host == AnyInterface || host == QLatin1String("::");
}

StreamSource::SrtMode modeOf(const QString &url)
{
    const QUrl parsed(url);
    const QString mode = QUrlQuery(parsed).queryItemValue(ModeKey).toLower();
    if (mode == QLatin1String("listener") || mode == QLatin1String("caller"))
        return mode == QLatin1String("caller") ? StreamSource::SrtMode::Caller : StreamSource::SrtMode::Listener;
    return isAnyInterface(parsed.host()) ? StreamSource::SrtMode::Listener : StreamSource::SrtMode::Caller;
}

QString listenHostOf(const QString &url)
{
    const QString host = QUrl(url).host();
    return isAnyInterface(host) ? QString() : host;
}

QString withListenHost(const QString &url, const QString &host)
{
    const QUrl parsed(url);
    const QString chosen = host.trimmed();
    return build(chosen.isEmpty() ? AnyInterface : chosen, parsed.port(), queryOf(parsed));
}

QString streamIdOf(const QString &url)
{
    return QUrlQuery(QUrl(url)).queryItemValue(StreamIdKey, QUrl::FullyDecoded);
}

QString withStreamId(const QString &url, const QString &streamId)
{
    QUrl parsed(url);
    QUrlQuery query(parsed);
    query.removeAllQueryItems(StreamIdKey);
    if (!streamId.trimmed().isEmpty())
        query.addQueryItem(StreamIdKey, streamId.trimmed());
    return build(parsed.host(), parsed.port(), query.query(QUrl::FullyEncoded));
}

} // namespace fourclip::SrtAddress
