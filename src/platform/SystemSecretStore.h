#pragma once

#include "SecretStore.h"

#include <memory>

namespace take {

// O cofre do sistema: Keychain no macOS; em memória onde ainda não há implementação.
std::unique_ptr<SecretStore> makeSystemSecretStore();

} // namespace take
