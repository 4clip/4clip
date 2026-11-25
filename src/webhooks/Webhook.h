#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QVariantMap>

namespace fourclip {

// Cabeçalho extra que o servidor do operador exige (ex.: Authorization). O valor é tratado
// como segredo: fica no cofre do sistema, nunca no QSettings nem no histórico.
struct WebhookHeader
{
    QString name;
    QString value;

    bool operator==(const WebhookHeader &) const = default;
};

// Um webhook (Configurações › Webhooks): para onde o 4clip avisa e quais eventos.
// Vale para o computador (QSettings do app), não para o preset: o servidor do painel da
// igreja é o mesmo qualquer que seja o evento aberto. O segredo HMAC e os valores dos
// cabeçalhos extras ficam no SecretStore (ver WebhookSecrets).
struct Webhook
{
    enum class Method { Post, Put };
    // Intervalo entre tentativas: crescente (10 s, 30 s, 90 s) ou fixo (10 s).
    enum class Backoff { Growing, Fixed };

    enum class Problem {
        None,
        MissingName,
        InvalidUrl, // só http:// ou https:// com host
        CredentialsInUrl, // usuário:senha@ na URL: vai no cabeçalho Authorization (cofre)
        NoEvents,
        UnknownEvent,
        InvalidHeader, // nome fora do padrão HTTP ou CR/LF no valor
        ReservedHeader, // Content-Type, User-Agent, Host, Content-Length, X-4clip-*
        TooManyHeaders,
        UnavailableEvent, // de plugin desativado, num webhook que ainda não o assinava
    };

    static constexpr int DefaultRetries = 3;
    static constexpr int DefaultTimeoutSeconds = 5;
    static constexpr int MaxHeaders = 10;
    static constexpr int MaxNameLength = 80;
    static constexpr int MaxUrlLength = 2048;
    static constexpr int FixedDelaySeconds = 10;

    QString id;
    QString name;
    Method method = Method::Post;
    QString url;
    QStringList events; // nomes técnicos: do 4clip (WebhookEvents) ou de plugins (WebhookCatalog)
    int retries = DefaultRetries;
    Backoff backoff = Backoff::Growing;
    int timeoutSeconds = DefaultTimeoutSeconds;
    bool autoPause = true;
    bool active = true;
    bool autoPaused = false; // pausado sozinho depois de falhas seguidas (aviso na tela)
    QList<WebhookHeader> headers;

    bool operator==(const Webhook &) const = default;

    bool subscribes(const QString &event) const { return events.contains(event); }
    QString methodName() const;
    // Segundos de espera antes da próxima tentativa, depois de `attemptsDone` tentativas.
    int retryDelaySeconds(int attemptsDone) const;
    Problem problem() const;

    static const QList<int> &retryChoices(); // 1, 3, 5
    static const QList<int> &timeoutChoices(); // 2, 5, 10 segundos
    static const QList<int> &growingDelaysSeconds(); // 10, 30, 90 (a última se repete)
    static bool isValidUrl(const QString &url);
    static bool isValidHeaderName(const QString &name);
    static bool isReservedHeader(const QString &name);

    // Chaves: id, name, method ("POST" | "PUT"), url, events, retries, backoff ("growing" |
    // "fixed"), timeoutSeconds, autoPause, active, autoPaused, headers [{name, value}].
    QVariantMap toMap() const;
    // Escolhas fora das opções voltam ao padrão; eventos com nome inválido ou repetidos saem
    // (os de plugin ficam, mesmo com o plugin desativado: WebhookEvents::isValidName).
    // O resto (URL, cabeçalhos, nome) vem como está: confira com problem().
    static Webhook fromMap(const QVariantMap &map);
};

} // namespace fourclip
