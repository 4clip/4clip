#include "StoreReply.h"

#include "StoreEndpoints.h"
#include "StoreErrors.h"
#include "StoreLogging.h"

#include <QNetworkReply>

namespace fourclip::store {

namespace {

constexpr int MaxRedirects = 5;

bool isDowngrade(const QUrl &from, const QUrl &to)
{
    return from.scheme().compare(QLatin1String("https"), Qt::CaseInsensitive) == 0
        && to.scheme().compare(QLatin1String("https"), Qt::CaseInsensitive) != 0;
}

} // namespace

QNetworkRequest StoreReply::request(const QUrl &url, std::chrono::milliseconds transferTimeout)
{
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::UserVerifiedRedirectPolicy);
    request.setMaximumRedirectsAllowed(MaxRedirects);
    request.setTransferTimeout(transferTimeout);
    return request;
}

StoreReply::StoreReply(QNetworkReply *reply, QObject *parent) : QObject(parent), m_reply(reply)
{
    connect(reply, &QNetworkReply::redirected, this, &StoreReply::checkRedirect);
    connect(reply, &QNetworkReply::finished, this, &StoreReply::finish);
}

StoreReply::~StoreReply()
{
    if (!m_reply)
        return;
    m_reply->disconnect(this);
    m_reply->abort();
    m_reply->deleteLater();
}

void StoreReply::fail(const QString &reason)
{
    if (m_finished || !m_failure.isEmpty())
        return;
    m_failure = reason;
    m_reply->abort();
}

void StoreReply::checkRedirect(const QUrl &target)
{
    const QUrl resolved = m_reply->url().resolved(target);
    if (StoreEndpoints::isAllowed(resolved) && !isDowngrade(m_reply->url(), resolved)) {
        emit m_reply->redirectAllowed();
        return;
    }
    qCWarning(lcPluginStore) << "Redirecionamento recusado para" << resolved.toDisplayString();
    fail(errors::unsafeAddress());
}

void StoreReply::finish()
{
    if (m_finished)
        return;
    m_finished = true;
    if (m_failure.isEmpty())
        m_failure = errors::fromReply(*m_reply);
    emit finished();
}

} // namespace fourclip::store
