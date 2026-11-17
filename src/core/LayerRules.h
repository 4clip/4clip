#pragma once

#include "Input.h"

#include <QList>
#include <QString>

namespace take {

// Regras das camadas (aba Camadas), que dependem dos outros inputs do projeto.
namespace LayerRules {

// Vazio quando as camadas de `input` são válidas dentro de `all` (os inputs do projeto,
// com a versão antiga de `input`); senão, o motivo para o operador.
QString validate(const Input &input, const QList<Input> &all);

} // namespace LayerRules
} // namespace take
