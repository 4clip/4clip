#include "WebhookEnvelope.h"

#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMessageAuthenticationCode>
#include <QRandomGenerator>

namespace fourclip {

namespace {

constexpr int DeliveryIdBytes = 6;
constexpr int IndentSpaces = 2;

QByteArray indent(int level)
{
    return QByteArray(level * IndentSpaces, ' ');
}

// Texto JSON de um valor simples (string com escape, número, bool, null).
QByteArray scalar(const QJsonValue &value)
{
    const QByteArray wrapped = QJsonDocument(QJsonArray {value}).toJson(QJsonDocument::Compact);
    return wrapped.mid(1, wrapped.size() - 2);
}

QByteArray write(const QJsonValue &value, int level);

QByteArray writeObject(const QJsonObject &object, int level)
{
    if (object.isEmpty())
        return QByteArrayLiteral("{}");
    QByteArray out("{\n");
    for (auto it = object.begin(); it != object.end(); ++it) {
        out += indent(level + 1) + scalar(it.key()) + ": " + write(it.value(), level + 1);
        out += std::next(it) == object.end() ? "\n" : ",\n";
    }
    return out + indent(level) + '}';
}

QByteArray writeArray(const QJsonArray &array, int level)
{
    if (array.isEmpty())
        return QByteArrayLiteral("[]");
    QByteArray out("[\n");
    for (qsizetype i = 0; i < array.size(); ++i) {
        out += indent(level + 1) + write(array.at(i), level + 1);
        out += i + 1 == array.size() ? "\n" : ",\n";
    }
    return out + indent(level) + ']';
}

QByteArray write(const QJsonValue &value, int level)
{
    if (value.isObject())
        return writeObject(value.toObject(), level);
    if (value.isArray())
        return writeArray(value.toArray(), level);
    return scalar(value);
}

QByteArray field(const char *key, const QByteArray &json, bool last = false)
{
    return indent(1) + '"' + key + "\": " + json + (last ? "\n" : ",\n");
}

} // namespace

// Escrito à mão para manter a ordem do envelope (o QJsonObject ordena as chaves).
QByteArray WebhookEnvelope::body() const
{
    QByteArray out("{\n");
    out += field("id", scalar(deliveryId));
    out += field("event", scalar(event));
    out += field("timestamp", scalar(formatTimestamp(timestamp)));
    out += field("project", scalar(project));
    out += field("fourclip_version", scalar(fourclipVersion));
    out += field("data", writeObject(data, 1), true);
    return out + "}\n";
}

QString WebhookEnvelope::newDeliveryId()
{
    QByteArray bytes(DeliveryIdBytes, Qt::Uninitialized);
    for (char &byte : bytes)
        byte = char(QRandomGenerator::system()->bounded(256));
    return QStringLiteral("dlv_") + QString::fromLatin1(bytes.toHex());
}

QString WebhookEnvelope::formatTimestamp(const QDateTime &when)
{
    const QDateTime local = when.toLocalTime();
    return local.toOffsetFromUtc(local.offsetFromUtc()).toString(Qt::ISODate);
}

QString WebhookEnvelope::signature(const QByteArray &body, const QString &secret)
{
    const QByteArray mac = QMessageAuthenticationCode::hash(body, secret.toUtf8(), QCryptographicHash::Sha256);
    return QStringLiteral("sha256=") + QString::fromLatin1(mac.toHex());
}

} // namespace fourclip
