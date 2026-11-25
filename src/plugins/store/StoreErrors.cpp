#include "StoreErrors.h"

#include <QCoreApplication>
#include <QNetworkReply>

namespace fourclip::store::errors {

namespace {

constexpr int HttpClientError = 400;
constexpr int HttpNotFound = 404;
constexpr int HttpServerError = 500;

QString fromHttpStatus(int status)
{
    if (status >= HttpServerError)
        return QCoreApplication::translate("PluginStore", "A loja está com problemas agora (HTTP %1). Tente de novo mais tarde.").arg(status);
    if (status == HttpNotFound)
        return notFound();
    return QCoreApplication::translate("PluginStore", "A loja recusou o pedido (HTTP %1).").arg(status);
}

QString fromNetworkError(QNetworkReply::NetworkError error)
{
    switch (error) {
    case QNetworkReply::ConnectionRefusedError:
    case QNetworkReply::HostNotFoundError:
    case QNetworkReply::RemoteHostClosedError:
    case QNetworkReply::TemporaryNetworkFailureError:
    case QNetworkReply::NetworkSessionFailedError:
    case QNetworkReply::UnknownNetworkError:
        return QCoreApplication::translate("PluginStore", "Sem conexão com a loja. Confira a internet deste computador.");
    case QNetworkReply::TimeoutError:
    case QNetworkReply::OperationCanceledError:
        return QCoreApplication::translate("PluginStore", "A loja demorou demais para responder.");
    case QNetworkReply::SslHandshakeFailedError:
        return QCoreApplication::translate("PluginStore", "A conexão com a loja não é segura (certificado inválido).");
    case QNetworkReply::InsecureRedirectError:
    case QNetworkReply::TooManyRedirectsError:
        return unsafeAddress();
    default:
        return QCoreApplication::translate("PluginStore", "Não foi possível falar com a loja.");
    }
}

} // namespace

QString notConfigured()
{
    return QCoreApplication::translate("PluginStore", "Loja não configurada.");
}

QString unsafeAddress()
{
    return QCoreApplication::translate("PluginStore", "Endereço da loja não permitido: use https.");
}

QString unsafePackageAddress()
{
    return QCoreApplication::translate("PluginStore", "Endereço do pacote não permitido: a loja precisa usar https.");
}

QString notFound()
{
    return QCoreApplication::translate("PluginStore", "Não encontrado na loja.");
}

QString fromReply(const QNetworkReply &reply)
{
    const int status = reply.attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status >= HttpClientError)
        return fromHttpStatus(status);
    if (reply.error() != QNetworkReply::NoError)
        return fromNetworkError(reply.error());
    return {};
}

} // namespace fourclip::store::errors
