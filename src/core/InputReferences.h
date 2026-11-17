#pragma once

#include "Input.h"

namespace take {
namespace InputReferences {

// Tira de `input` as camadas e os gatilhos que usam `removed`. Devolve true se mudou algo.
bool forget(Input &input, InputId removed);

} // namespace InputReferences
} // namespace take
