#pragma once

#include "ApiTransport.h"

#include <QObject>
#include <QUrl>

class QNetworkAccessManager;
class QNetworkReply;

namespace take::meuhinario {

// ApiTransport sobre QNetworkAccessManager. Tudo assíncrono, na thread do objeto.
class NetworkTransport : public QObject, public ApiTransport
{
    Q_OBJECT

public:
    static constexpr int DefaultTimeoutMs = 15000;

    struct Options
    {
        QUrl baseUrl = QUrl(QStringLiteral("https://meuhinario.com.br"));
        QString appVersion; // vazio = QCoreApplication::applicationVersion()
        int timeoutMs = DefaultTimeoutMs;
    };

    explicit NetworkTransport(const Options &options, QObject *parent = nullptr);

    QUrl baseUrl() const { return m_options.baseUrl; }
    void send(const ApiRequest &request, const QObject *context, TransportCallback done) override;

private:
    QUrl urlFor(const ApiRequest &request) const;
    QNetworkReply *dispatch(const ApiRequest &request);
    static ApiResponse responseOf(QNetworkReply *reply);

    Options m_options;
    QByteArray m_userAgent;
    QNetworkAccessManager *m_network = nullptr;
};

} // namespace take::meuhinario
