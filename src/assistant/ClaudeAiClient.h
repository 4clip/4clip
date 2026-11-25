#pragma once

#include "AiClient.h"
#include "ClaudeMessages.h"

#include <QCoreApplication>
#include <QObject>
#include <QPointer>
#include <QUrl>

#include <chrono>
#include <functional>

class QNetworkAccessManager;
class QNetworkReply;

namespace fourclip {

// A IA de verdade: a API Messages da Claude por HTTPS, com a chave do usuário.
// Um pedido por vez; sem chave, responde a falha sem ir à rede.
class ClaudeAiClient : public QObject, public AiClient
{
    Q_OBJECT

public:
    static inline const QUrl DefaultEndpoint = QUrl(QStringLiteral("https://api.anthropic.com/v1/messages"));
    // Ao vivo, esperar mais que isso não ajuda: o operador corta no botão.
    static constexpr std::chrono::milliseconds DefaultTimeout{45000};

    struct Config
    {
        QNetworkAccessManager *network = nullptr;
        std::function<QString()> apiKey; // lida a cada pedido (a chave pode mudar nas configurações)
        QUrl endpoint = DefaultEndpoint;
        ClaudeSettings settings = {};
        std::chrono::milliseconds timeout = DefaultTimeout;
    };

    explicit ClaudeAiClient(Config config, QObject *parent = nullptr);
    ~ClaudeAiClient() override;

    void send(const AiRequest &request, Done done) override;
    void cancel() override;

private:
    void finish(QNetworkReply *reply);
    // Entrega a resposta fora de send(), como a interface promete.
    void deliverLater(const AiReply &reply);

    Config m_config;
    QPointer<QNetworkReply> m_reply;
    Done m_done;
    quint64 m_sequence = 0; // muda a cada pedido e a cada cancel
};

} // namespace fourclip
