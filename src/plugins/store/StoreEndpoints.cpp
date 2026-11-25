#include "StoreEndpoints.h"

#include <QUrlQuery>

namespace fourclip::store {

namespace {

bool isLoopbackHost(const QString &host)
{
    return host == QLatin1String("127.0.0.1") || host == QLatin1String("localhost")
        || host == QLatin1String("::1");
}

// "https://loja/fourclip" e "https://loja/fourclip/" resolvem "api/v1/…" no mesmo lugar.
QUrl asDirectory(QUrl base)
{
    if (!base.path().endsWith(QLatin1Char('/')))
        base.setPath(base.path() + QLatin1Char('/'));
    return base;
}

} // namespace

StoreEndpoints::StoreEndpoints(QUrl base) : m_base(asDirectory(std::move(base))) {}

bool StoreEndpoints::isConfigured() const
{
    return !m_base.host().isEmpty();
}

bool StoreEndpoints::isAllowed(const QUrl &url)
{
    if (!url.isValid() || url.host().isEmpty() || !url.userInfo().isEmpty())
        return false;
    const QString scheme = url.scheme().toLower();
    if (scheme == QLatin1String("https"))
        return true;
    return scheme == QLatin1String("http") && isLoopbackHost(url.host().toLower());
}

QUrl StoreEndpoints::catalog(const StoreQuery &query) const
{
    return api(QStringLiteral("api/v1/catalog"), query);
}

QUrl StoreEndpoints::details(const QString &pluginId, const StoreQuery &query) const
{
    return api(QStringLiteral("api/v1/plugins/") + pluginId, query);
}

QUrl StoreEndpoints::resolve(const QUrl &url) const
{
    const QUrl resolved = url.isRelative() ? m_base.resolved(url) : url;
    return isAllowed(resolved) ? resolved : QUrl();
}

QUrl StoreEndpoints::api(const QString &path, const StoreQuery &query) const
{
    QUrl url = m_base.resolved(QUrl(path));
    QUrlQuery items;
    items.addQueryItem(QStringLiteral("fourclip"), query.fourclipVersion);
    items.addQueryItem(QStringLiteral("platform"), query.platform);
    items.addQueryItem(QStringLiteral("channel"), query.channel);
    url.setQuery(items);
    return url;
}

} // namespace fourclip::store
