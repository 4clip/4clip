#include "WebhookPayloads.h"

#include "ApiInputs.h"
#include "InputModel.h"

namespace fourclip::WebhookPayloads {

namespace {

const QString IdKey = QStringLiteral("id");
const QString TypeKey = QStringLiteral("type");
const QString KindKey = QStringLiteral("kind");

} // namespace

QJsonValue input(const InputModel &inputs, InputId id)
{
    const Input *found = inputs.find(id);
    if (!found)
        return QJsonValue::Null;
    return QJsonObject {
        {IdKey, id},
        {QStringLiteral("number"), inputs.rowOf(id) + 1},
        {QStringLiteral("name"), found->name},
        {TypeKey, ApiInputs::kindKey(found->kind)},
    };
}

InputId idOf(const QJsonValue &input)
{
    return input.isObject() ? input.toObject().value(IdKey).toInt(NoInput) : NoInput;
}

QJsonObject fromApiInput(const QJsonObject &apiInput)
{
    QJsonObject result = apiInput;
    result.insert(TypeKey, result.take(KindKey));
    return result;
}

} // namespace fourclip::WebhookPayloads
