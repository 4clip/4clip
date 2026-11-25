#pragma once

#include "AssistantAction.h"

#include <QCoreApplication>
#include <QString>

namespace fourclip {

class InputModel;

// O texto de uma ação para o operador, nos cartões: "Fade · Câmera Geral · 500 ms".
// O input aparece pelo nome, nunca pela posição, para o operador saber o que vai ao ar.
class ActionSummary
{
    Q_DECLARE_TR_FUNCTIONS(ActionSummary)

public:
    static QString of(const AssistantAction &action, const ApiParams &params, const InputModel &inputs);

private:
    static QString valueOf(const ActionParam &param, const QString &value, const InputModel &inputs);
};

} // namespace fourclip
