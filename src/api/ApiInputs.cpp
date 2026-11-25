#include "ApiInputs.h"

#include "InputModel.h"

#include <QJsonObject>
#include <QMetaEnum>

namespace fourclip::ApiInputs {

namespace {

const QString IdPrefix = QStringLiteral("id:");

InputId byNumber(const InputModel &inputs, int number)
{
    const int row = number - 1;
    return row >= 0 && row < inputs.count() ? inputs.inputs().at(row).id : NoInput;
}

InputId byName(const InputModel &inputs, const QString &name)
{
    for (const Input &input : inputs.inputs()) {
        if (input.name == name)
            return input.id;
    }
    return NoInput;
}

InputId byId(const InputModel &inputs, const QString &text)
{
    bool ok = false;
    const InputId id = text.toInt(&ok);
    return ok && inputs.contains(id) ? id : NoInput;
}

} // namespace

InputId resolve(const InputModel &inputs, const QString &reference)
{
    const QString text = reference.trimmed();
    bool isNumber = false;
    const int number = text.toInt(&isNumber);
    if (isNumber)
        return byNumber(inputs, number);
    const InputId named = byName(inputs, reference);
    if (named != NoInput)
        return named;
    if (text.startsWith(IdPrefix, Qt::CaseInsensitive))
        return byId(inputs, text.mid(IdPrefix.size()));
    return NoInput;
}

QJsonValue reference(const InputModel &inputs, InputId id)
{
    const Input *input = inputs.find(id);
    if (!input)
        return QJsonValue::Null;
    return QJsonObject{
        {QStringLiteral("id"), input->id},
        {QStringLiteral("number"), inputs.rowOf(id) + 1},
        {QStringLiteral("name"), input->name},
    };
}

QString kindKey(InputKind::Value kind)
{
    QString key = QString::fromLatin1(QMetaEnum::fromType<InputKind::Value>().valueToKey(kind));
    if (!key.isEmpty())
        key[0] = key.at(0).toLower();
    return key;
}

} // namespace fourclip::ApiInputs
