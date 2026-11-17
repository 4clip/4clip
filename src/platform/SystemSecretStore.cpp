#include "SystemSecretStore.h"

#include "MemorySecretStore.h"

#ifdef Q_OS_MACOS
#include "KeychainSecretStore.h"
#endif

namespace take {

std::unique_ptr<SecretStore> makeSystemSecretStore()
{
#ifdef Q_OS_MACOS
    return std::make_unique<KeychainSecretStore>(QStringLiteral("Take"));
#else
    return std::make_unique<MemorySecretStore>();
#endif
}

} // namespace take
