#include "SystemSecretStore.h"

#include "MemorySecretStore.h"

#include <QtGlobal>

#ifdef Q_OS_MACOS
#include "KeychainSecretStore.h"
#endif

namespace airo {

// Ferramenta de desenvolvimento: AIRO_MEMORY_SECRETS=1 guarda os segredos só em memória. Serve
// para capturas e testes manuais sem tocar no Keychain (que pede permissão a cada build novo).
std::unique_ptr<SecretStore> makeSystemSecretStore()
{
    if (qEnvironmentVariableIsSet("AIRO_MEMORY_SECRETS"))
        return std::make_unique<MemorySecretStore>();
#ifdef Q_OS_MACOS
    return std::make_unique<KeychainSecretStore>(QStringLiteral("Airo"));
#else
    return std::make_unique<MemorySecretStore>();
#endif
}

} // namespace airo
