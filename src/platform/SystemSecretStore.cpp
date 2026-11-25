#include "SystemSecretStore.h"

#include "Logging.h"
#include "MemorySecretStore.h"

#include <QtGlobal>

#if defined(Q_OS_MACOS)
#include "KeychainSecretStore.h"
#elif defined(Q_OS_WIN)
#include "WindowsSecretStore.h"
#elif defined(AIRO_HAS_LIBSECRET)
#include "LibsecretSecretStore.h"
#endif

namespace airo {

namespace {

std::unique_ptr<SecretStore> makePlatformSecretStore(const QString &service)
{
#if defined(Q_OS_MACOS)
    return std::make_unique<KeychainSecretStore>(service);
#elif defined(Q_OS_WIN)
    return std::make_unique<WindowsSecretStore>(service);
#elif defined(AIRO_HAS_LIBSECRET)
    return std::make_unique<LibsecretSecretStore>(service);
#else
    Q_UNUSED(service)
    qCWarning(lcOutput) << "Airo compilado sem libsecret: chaves e tokens ficam só em memória e somem ao fechar";
    return std::make_unique<MemorySecretStore>();
#endif
}

} // namespace

// Ferramenta de desenvolvimento: AIRO_MEMORY_SECRETS=1 guarda os segredos só em memória. Serve
// para capturas e testes manuais sem tocar no cofre do sistema (o Keychain pede permissão a cada
// build novo).
std::unique_ptr<SecretStore> makeSystemSecretStore()
{
    if (qEnvironmentVariableIsSet("AIRO_MEMORY_SECRETS"))
        return std::make_unique<MemorySecretStore>();
    return makePlatformSecretStore(QStringLiteral("Airo"));
}

} // namespace airo
