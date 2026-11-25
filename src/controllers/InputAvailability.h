#pragma once

#include "InputKind.h"

#include <QString>

namespace fourclip {

class Engine;

// A única pergunta "este tipo de input dá para usar neste computador?". Junta o que o catálogo
// sabe (tipo de etapa futura, InputCatalog) e o que só o motor sabe (o runtime do NDI). Usada
// pelo trilho e pela validação (InputsController) e pela prévia do rascunho
// (DraftPreviewController), para os dois nunca discordarem.
namespace InputAvailability {

// Vazio se dá; senão, o motivo para o operador (traduzido na hora). Sem motor: como um motor
// que não tem o recurso.
QString problem(InputKind::Value kind, const Engine *engine);

} // namespace InputAvailability
} // namespace fourclip
