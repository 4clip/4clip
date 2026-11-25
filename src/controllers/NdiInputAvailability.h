#pragma once

#include "RuntimeState.h"

#include <QString>

namespace fourclip {

// Se o input NDI dá para ser usado com o runtime que o motor tem. O catálogo de tipos não
// conhece o motor; o InputsController pergunta aqui pelo tipo Network (trilho do Adicionar
// input e validação do rascunho).
namespace NdiInputAvailability {

// Vazio com o runtime pronto; senão, o motivo para o operador (traduzido na hora).
QString problem(RuntimeState state);

} // namespace NdiInputAvailability
} // namespace fourclip
