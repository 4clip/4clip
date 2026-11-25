#include "ApiTransitionState.h"

#include "TransitionsController.h"

#include <QJsonArray>

namespace fourclip {

QJsonObject ApiTransitionState::data(const TransitionsController *transitions)
{
    if (!transitions)
        return {};
    const QStringList names = transitions->names();
    QJsonArray list;
    for (int index = 0; index < TransitionButtonCount; ++index) {
        const TransitionSpec spec = transitions->button(index);
        list.append(QJsonObject{
            {QStringLiteral("number"), index + 1},
            {QStringLiteral("name"), names.value(index)},
            {QStringLiteral("kind"), Transitions::kindName(spec.kind)},
            {QStringLiteral("durationMs"), spec.durationMs},
        });
    }
    return {{QStringLiteral("transitions"), list}};
}

} // namespace fourclip
