#pragma once

#include "BibleError.h"

#include <QString>

namespace take::biblia {

// O texto, traduzido, que o operador vê para cada erro de download da Bíblia (BibleError).
namespace ErrorTexts {

// Vazio para BibleError::None.
QString of(BibleError error);

} // namespace ErrorTexts

} // namespace take::biblia
