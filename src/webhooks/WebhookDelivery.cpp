#include "WebhookDelivery.h"

#include <QJsonArray>
#include <QRandomGenerator>

#include <array>
#include <utility>

namespace fourclip {

namespace {

constexpr int KeyBytes = 8;

const std::array<std::pair<WebhookDelivery::State, QLatin1String>, 5> StateNames {{
    {WebhookDelivery::State::Pending, QLatin1String("pending")},
    {WebhookDelivery::State::Retrying, QLatin1String("retrying")},
    {WebhookDelivery::State::Delivered, QLatin1String("delivered")},
    {WebhookDelivery::State::Failed, QLatin1String("failed")},
    {WebhookDelivery::State::Dropped, QLatin1String("dropped")},
}};

const std::array<std::pair<WebhookDelivery::Kind, QLatin1String>, 3> KindNames {{
    {WebhookDelivery::Kind::Event, QLatin1String("event")},
    {WebhookDelivery::Kind::Test, QLatin1String("test")},
    {WebhookDelivery::Kind::Redelivery, QLatin1String("redelivery")},
}};

template<typename Value, std::size_t Size>
QString nameOf(const std::array<std::pair<Value, QLatin1String>, Size> &names, Value value)
{
    for (const auto &[candidate, name] : names) {
        if (candidate == value)
            return name;
    }
    return {};
}

template<typename Value, std::size_t Size>
Value valueOf(const std::array<std::pair<Value, QLatin1String>, Size> &names, const QString &name, Value fallback)
{
    for (const auto &[candidate, candidateName] : names) {
        if (candidateName == name)
            return candidate;
    }
    return fallback;
}

QJsonArray headersToJson(const QList<QPair<QString, QString>> &headers)
{
    QJsonArray list;
    for (const auto &[name, value] : headers)
        list.append(QJsonArray {name, value});
    return list;
}

QList<QPair<QString, QString>> headersFromJson(const QJsonArray &list)
{
    QList<QPair<QString, QString>> headers;
    for (const QJsonValue &item : list) {
        const QJsonArray pair = item.toArray();
        headers.append({pair.at(0).toString(), pair.at(1).toString()});
    }
    return headers;
}

} // namespace

QJsonObject WebhookDelivery::toJson() const
{
    return {
        {QStringLiteral("key"), key},
        {QStringLiteral("webhook"), webhookId},
        {QStringLiteral("delivery"), deliveryId},
        {QStringLiteral("event"), event},
        {QStringLiteral("kind"), nameOf(KindNames, kind)},
        {QStringLiteral("createdAt"), createdAt.toString(Qt::ISODateWithMs)},
        {QStringLiteral("state"), stateName(state)},
        {QStringLiteral("attempts"), attempts},
        {QStringLiteral("status"), statusCode},
        {QStringLiteral("durationMs"), durationMs},
        {QStringLiteral("timedOut"), timedOut},
        {QStringLiteral("method"), method},
        {QStringLiteral("url"), url},
        {QStringLiteral("headers"), headersToJson(headers)},
        {QStringLiteral("body"), QString::fromUtf8(body)},
        {QStringLiteral("response"), response},
        {QStringLiteral("error"), error},
    };
}

std::optional<WebhookDelivery> WebhookDelivery::fromJson(const QJsonObject &json)
{
    WebhookDelivery delivery;
    delivery.key = json.value(QStringLiteral("key")).toString();
    delivery.webhookId = json.value(QStringLiteral("webhook")).toString();
    delivery.createdAt = QDateTime::fromString(json.value(QStringLiteral("createdAt")).toString(), Qt::ISODateWithMs);
    if (delivery.key.isEmpty() || delivery.webhookId.isEmpty() || !delivery.createdAt.isValid())
        return std::nullopt;
    delivery.deliveryId = json.value(QStringLiteral("delivery")).toString();
    delivery.event = json.value(QStringLiteral("event")).toString();
    delivery.kind = valueOf(KindNames, json.value(QStringLiteral("kind")).toString(), Kind::Event);
    // Uma entrega que estava na fila quando o 4clip fechou não volta a ser enviada.
    delivery.state = valueOf(StateNames, json.value(QStringLiteral("state")).toString(), State::Failed);
    if (!delivery.isFinal())
        delivery.state = State::Dropped;
    delivery.attempts = json.value(QStringLiteral("attempts")).toInt();
    delivery.statusCode = json.value(QStringLiteral("status")).toInt();
    delivery.durationMs = json.value(QStringLiteral("durationMs")).toInteger();
    delivery.timedOut = json.value(QStringLiteral("timedOut")).toBool();
    delivery.method = json.value(QStringLiteral("method")).toString();
    delivery.url = json.value(QStringLiteral("url")).toString();
    delivery.headers = headersFromJson(json.value(QStringLiteral("headers")).toArray());
    delivery.body = json.value(QStringLiteral("body")).toString().toUtf8();
    delivery.response = json.value(QStringLiteral("response")).toString();
    delivery.error = json.value(QStringLiteral("error")).toString();
    return delivery;
}

QString WebhookDelivery::newKey()
{
    QByteArray bytes(KeyBytes, Qt::Uninitialized);
    for (char &byte : bytes)
        byte = char(QRandomGenerator::global()->bounded(256));
    return QString::fromLatin1(bytes.toHex());
}

QString WebhookDelivery::stateName(State state)
{
    return nameOf(StateNames, state);
}

} // namespace fourclip
