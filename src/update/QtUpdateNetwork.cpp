#include "QtUpdateNetwork.h"

#include "Logging.h"
#include "QtUpdateTransfer.h"

#include <QCoreApplication>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSysInfo>

namespace fourclip {

namespace {

constexpr int TransferTimeoutMs = 60 * 1000; // sem dados por um minuto: falha

QNetworkRequest requestFor(const QUrl &url)
{
    QNetworkRequest request(url);
    // Nada além da versão e do sistema: sem id do computador, do projeto ou da igreja.
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("4clip/%1 (%2)").arg(QCoreApplication::applicationVersion(), QSysInfo::productType()));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    request.setTransferTimeout(TransferTimeoutMs);
    return request;
}

} // namespace

QtUpdateNetwork::QtUpdateNetwork(QNetworkAccessManager *network)
    : m_network(network)
{
}

UpdateTransfer *QtUpdateNetwork::fetch(const QUrl &url, qint64 maxBytes, QObject *parent)
{
    return new QtUpdateTransfer(m_network->get(requestFor(url)), nullptr, maxBytes, parent);
}

UpdateTransfer *QtUpdateNetwork::download(const QUrl &url, const QString &filePath, qint64 maxBytes, QObject *parent)
{
    auto file = std::make_unique<QFile>(filePath);
    if (!file->open(QIODevice::WriteOnly | QIODevice::Truncate)) // fechado: o pedido falha logo
        qCWarning(lcUpdates) << "Não deu para criar" << filePath;
    return new QtUpdateTransfer(m_network->get(requestFor(url)), std::move(file), maxBytes, parent);
}

} // namespace fourclip
