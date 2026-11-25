#include "Webhook.h"

#include "WebhookEvents.h"

#include <QUrl>


namespace fourclip {

namespace {

const QString IdKey = QStringLiteral("id");
const QString NameKey = QStringLiteral("name");
const QString MethodKey = QStringLiteral("method");
const QString UrlKey = QStringLiteral("url");
const QString EventsKey = QStringLiteral("events");
const QString RetriesKey = QStringLiteral("retries");
const QString BackoffKey = QStringLiteral("backoff");
const QString TimeoutKey = QStringLiteral("timeoutSeconds");
const QString AutoPauseKey = QStringLiteral("autoPause");
const QString ActiveKey = QStringLiteral("active");
const QString AutoPausedKey = QStringLiteral("autoPaused");
const QString HeadersKey = QStringLiteral("headers");
const QString ValueKey = QStringLiteral("value");

const QString PutName = QStringLiteral("PUT");
const QString PostName = QStringLiteral("POST");
const QString FixedName = QStringLiteral("fixed");
const QString GrowingName = QStringLiteral("growing");


// Caracteres de "token" do HTTP (RFC 9110): o que pode ir no nome de um cabeçalho.
bool isTokenChar(QChar c)
{
    static const QString symbols = QStringLiteral("!#$%&'*+-.^_`|~");
    return (c.unicode() < 128 && c.isLetterOrNumber()) || symbols.contains(c);
}

bool hasLineBreak(const QString &text)
{
    return text.contains(QLatin1Char('\r')) || text.contains(QLatin1Char('\n')) || text.contains(QChar(0));
}

int choiceOr(const QVariant &value, const QList<int> &choices, int fallback)
{
    const int number = value.toInt();
    return choices.contains(number) ? number : fallback;
}

QStringList knownEvents(const QStringList &names)
{
    QStringList events;
    for (const QString &name : names) {
        if (WebhookEvents::isValidName(name) && !events.contains(name))
            events.append(name);
    }
    return events;
}

QList<WebhookHeader> headersFrom(const QVariantList &list)
{
    QList<WebhookHeader> headers;
    for (const QVariant &item : list) {
        const QVariantMap map = item.toMap();
        headers.append({map.value(NameKey).toString().trimmed(), map.value(ValueKey).toString()});
    }
    return headers;
}

Webhook::Problem headerProblem(const QList<WebhookHeader> &headers)
{
    if (headers.size() > Webhook::MaxHeaders)
        return Webhook::Problem::TooManyHeaders;
    for (const WebhookHeader &header : headers) {
        if (!Webhook::isValidHeaderName(header.name) || hasLineBreak(header.value))
            return Webhook::Problem::InvalidHeader;
        if (Webhook::isReservedHeader(header.name))
            return Webhook::Problem::ReservedHeader;
    }
    return Webhook::Problem::None;
}

} // namespace

QString Webhook::methodName() const
{
    return method == Method::Put ? PutName : PostName;
}

int Webhook::retryDelaySeconds(int attemptsDone) const
{
    if (backoff == Backoff::Fixed)
        return FixedDelaySeconds;
    const QList<int> &delays = growingDelaysSeconds();
    return delays.at(qBound(0, attemptsDone - 1, int(delays.size()) - 1));
}

Webhook::Problem Webhook::problem() const
{
    if (name.trimmed().isEmpty() || name.size() > MaxNameLength)
        return Problem::MissingName;
    if (!isValidUrl(url))
        return Problem::InvalidUrl;
    if (!QUrl(url).userInfo().isEmpty())
        return Problem::CredentialsInUrl;
    if (events.isEmpty())
        return Problem::NoEvents;
    for (const QString &event : events) {
        if (!WebhookEvents::isValidName(event))
            return Problem::UnknownEvent;
    }
    return headerProblem(headers);
}

const QList<int> &Webhook::retryChoices()
{
    static const QList<int> choices {1, 3, 5};
    return choices;
}

// Crescente: 10 s, 30 s e 90 s (e 90 s dali em diante, nas 5 tentativas).
const QList<int> &Webhook::growingDelaysSeconds()
{
    static const QList<int> delays {10, 30, 90};
    return delays;
}

const QList<int> &Webhook::timeoutChoices()
{
    static const QList<int> choices {2, 5, 10};
    return choices;
}

bool Webhook::isValidUrl(const QString &url)
{
    if (url.size() > MaxUrlLength || hasLineBreak(url))
        return false;
    const QUrl parsed(url, QUrl::StrictMode);
    const QString scheme = parsed.scheme().toLower();
    return parsed.isValid() && (scheme == QLatin1String("http") || scheme == QLatin1String("https"))
        && !parsed.host().isEmpty();
}

bool Webhook::isValidHeaderName(const QString &name)
{
    if (name.isEmpty())
        return false;
    for (QChar c : name) {
        if (!isTokenChar(c))
            return false;
    }
    return true;
}

// O 4clip escreve estes; deixar o operador trocar quebraria a assinatura ou o corpo.
bool Webhook::isReservedHeader(const QString &name)
{
    static const QStringList reserved {QStringLiteral("content-type"), QStringLiteral("content-length"),
        QStringLiteral("host"), QStringLiteral("user-agent")};
    const QString lower = name.trimmed().toLower();
    return reserved.contains(lower) || lower.startsWith(QLatin1String("x-fourclip-"));
}

QVariantMap Webhook::toMap() const
{
    QVariantList headerList;
    for (const WebhookHeader &header : headers)
        headerList.append(QVariantMap {{NameKey, header.name}, {ValueKey, header.value}});
    return {
        {IdKey, id},
        {NameKey, name},
        {MethodKey, methodName()},
        {UrlKey, url},
        {EventsKey, events},
        {RetriesKey, retries},
        {BackoffKey, backoff == Backoff::Fixed ? FixedName : GrowingName},
        {TimeoutKey, timeoutSeconds},
        {AutoPauseKey, autoPause},
        {ActiveKey, active},
        {AutoPausedKey, autoPaused},
        {HeadersKey, headerList},
    };
}

Webhook Webhook::fromMap(const QVariantMap &map)
{
    Webhook hook;
    hook.id = map.value(IdKey).toString();
    hook.name = map.value(NameKey).toString().trimmed();
    hook.method = map.value(MethodKey).toString().toUpper() == PutName ? Method::Put : Method::Post;
    hook.url = map.value(UrlKey).toString().trimmed();
    hook.events = knownEvents(map.value(EventsKey).toStringList());
    hook.retries = choiceOr(map.value(RetriesKey), retryChoices(), DefaultRetries);
    hook.backoff = map.value(BackoffKey).toString() == FixedName ? Backoff::Fixed : Backoff::Growing;
    hook.timeoutSeconds = choiceOr(map.value(TimeoutKey), timeoutChoices(), DefaultTimeoutSeconds);
    hook.autoPause = map.value(AutoPauseKey, true).toBool();
    hook.active = map.value(ActiveKey, true).toBool();
    hook.autoPaused = !hook.active && map.value(AutoPausedKey, false).toBool();
    hook.headers = headersFrom(map.value(HeadersKey).toList());
    return hook;
}

} // namespace fourclip
