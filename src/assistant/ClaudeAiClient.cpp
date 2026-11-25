#include "ClaudeAiClient.h"

#include "Logging.h"

#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>

#include <utility>

namespace fourclip {

ClaudeAiClient::ClaudeAiClient(Config config, QObject *parent)
    : QObject(parent)
    , m_config(std::move(config))
{
    Q_ASSERT(m_config.network && m_config.apiKey);
}

ClaudeAiClient::~ClaudeAiClient()
{
    cancel();
}

void ClaudeAiClient::send(const AiRequest &request, Done done)
{
    cancel();
    m_done = std::move(done);
    const QString key = m_config.apiKey().trimmed();
    if (key.isEmpty()) {
        deliverLater(ClaudeMessages::missingKey());
        return;
    }
    QNetworkRequest http(m_config.endpoint);
    http.setHeader(QNetworkRequest::ContentTypeHeader, QByteArrayLiteral("application/json"));
    http.setRawHeader(QByteArrayLiteral("x-api-key"), key.toUtf8());
    http.setRawHeader(QByteArrayLiteral("anthropic-version"), ClaudeMessages::ApiVersion);
    http.setRawHeader(QByteArrayLiteral("anthropic-beta"), ClaudeMessages::Betas);
    http.setTransferTimeout(m_config.timeout);
    const QByteArray body = QJsonDocument(ClaudeMessages::body(request, m_config.settings)).toJson(QJsonDocument::Compact);
    QNetworkReply *reply = m_config.network->post(http, body);
    m_reply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply] { finish(reply); });
    qCDebug(lcAssistant) << "Pedido à IA:" << request.turns.size() << "turnos," << body.size() << "bytes";
}

void ClaudeAiClient::cancel()
{
    ++m_sequence;
    m_done = nullptr;
    if (!m_reply)
        return;
    QNetworkReply *reply = std::exchange(m_reply, nullptr);
    reply->disconnect(this);
    reply->abort();
    reply->deleteLater();
}

void ClaudeAiClient::finish(QNetworkReply *reply)
{
    reply->deleteLater();
    if (reply != m_reply)
        return;
    m_reply = nullptr;
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    AiReply result;
    if (status == 0) {
        qCInfo(lcAssistant) << "Sem resposta da IA:" << reply->errorString();
        // Nosso cancel() desliga o sinal antes de abortar: cancelado aqui só pelo tempo limite.
        const QNetworkReply::NetworkError error = reply->error();
        result = ClaudeMessages::networkFailure(error == QNetworkReply::OperationCanceledError
                                                || error == QNetworkReply::TimeoutError);
    } else {
        result = ClaudeMessages::reply(status, reply->readAll());
        if (result.status == AiReply::Status::Failed)
            qCInfo(lcAssistant) << "A IA respondeu com erro" << status << result.error;
    }
    if (Done done = std::exchange(m_done, nullptr))
        done(result);
}

void ClaudeAiClient::deliverLater(const AiReply &reply)
{
    const quint64 sequence = m_sequence;
    QTimer::singleShot(0, this, [this, reply, sequence] {
        if (sequence != m_sequence)
            return; // outro pedido (ou um cancel) veio antes
        if (Done done = std::exchange(m_done, nullptr))
            done(reply);
    });
}

} // namespace fourclip
