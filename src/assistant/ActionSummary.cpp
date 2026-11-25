#include "ActionSummary.h"

#include "ApiInputs.h"
#include "InputModel.h"

namespace fourclip {

namespace {

const QString Separator = QStringLiteral(" · ");

} // namespace

QString ActionSummary::of(const AssistantAction &action, const ApiParams &params, const InputModel &inputs)
{
    QStringList parts{action.label};
    for (const ActionParam &param : action.params) {
        const auto value = params.constFind(param.name);
        if (value != params.cend())
            parts.append(valueOf(param, *value, inputs));
    }
    return parts.join(Separator);
}

QString ActionSummary::valueOf(const ActionParam &param, const QString &value, const InputModel &inputs)
{
    if (param.name == QLatin1String("input")) {
        const Input *input = inputs.find(ApiInputs::resolve(inputs, value));
        return input ? input->name : value;
    }
    if (param.name == QLatin1String("duration"))
        return tr("%1 ms").arg(value);
    if (param.name == QLatin1String("number"))
        return tr("hino %1").arg(value);
    if (param.name == QLatin1String("value") && value == QLatin1String("chorus"))
        return tr("refrão");
    return value;
}

} // namespace fourclip
