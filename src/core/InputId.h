#pragma once

namespace fourclip {

// Identificador estável de um input dentro do projeto. Não é a posição na grade
// (essa é o "número" mostrado ao operador e muda quando os inputs são reordenados).
using InputId = int;
inline constexpr InputId NoInput = -1;

} // namespace fourclip
