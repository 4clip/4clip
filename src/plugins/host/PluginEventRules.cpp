#include "PluginEventRules.h"

#include <QtNumeric>

#include <algorithm>

namespace fourclip::PluginEventRules {

namespace {

bool isPlainJsonType(int type)
{
    switch (type) {
    case QMetaType::UnknownType:
    case QMetaType::Nullptr:
    case QMetaType::Bool:
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
    case QMetaType::QString:
    case QMetaType::QStringList:
        return true;
    default:
        return false;
    }
}

template<typename Container>
bool allJson(const Container &values)
{
    return std::all_of(values.cbegin(), values.cend(), [](const QVariant &item) { return isJsonValue(item); });
}

} // namespace

bool isValidName(const QString &name)
{
    return EventName::isValid(name);
}

bool isJsonValue(const QVariant &value)
{
    const int type = value.metaType().id();
    if (isPlainJsonType(type))
        return true;
    if (type == QMetaType::Double || type == QMetaType::Float)
        return qIsFinite(value.toDouble()); // JSON não tem NaN nem infinito
    if (type == QMetaType::QVariantList)
        return allJson(value.toList());
    if (type == QMetaType::QVariantMap)
        return allJson(value.toMap());
    if (type == QMetaType::QVariantHash)
        return allJson(value.toHash());
    return false;
}

QList<plugin::Event> validEvents(const QList<plugin::Event> &events, const ReservedName &reserved)
{
    QList<plugin::Event> result;
    QStringList names;
    for (const plugin::Event &event : events) {
        const bool isReserved = reserved && reserved(event.name);
        if (!isValidName(event.name) || isReserved || names.contains(event.name) || !toJson(event.example))
            continue;
        names.append(event.name);
        result.append(event);
    }
    return result;
}

std::optional<QJsonObject> toJson(const QVariantMap &data)
{
    if (!isJsonValue(data))
        return std::nullopt;
    return QJsonObject::fromVariantMap(data);
}

} // namespace fourclip::PluginEventRules
