#pragma once

#include "SecretStore.h"

#include <memory>

namespace airo {

// O cofre do sistema: Keychain no macOS, Gerenciador de Credenciais no Windows e Secret Service
// (libsecret) no Linux. Linux compilado sem libsecret: em memória, com aviso no log.
std::unique_ptr<SecretStore> makeSystemSecretStore();

} // namespace airo
