#include "SystemSecretStore.h"

#include "Logging.h"
#include "MemorySecretStore.h"
#include "MigratingSecretStore.h"

#include <QtGlobal>

#if defined(Q_OS_MACOS)
#include "KeychainSecretStore.h"
#elif defined(Q_OS_WIN)
#include "WindowsSecretStore.h"
#elif defined(FOURCLIP_HAS_LIBSECRET)
#include "LibsecretSecretStore.h"
#endif

namespace fourclip {

namespace {

std::unique_ptr<SecretStore> makePlatformSecretStore(const QString &service)
{
#if defined(Q_OS_MACOS)
    return std::make_unique<KeychainSecretStore>(service);
#elif defined(Q_OS_WIN)
    return std::make_unique<WindowsSecretStore>(service);
#elif defined(FOURCLIP_HAS_LIBSECRET)
    return std::make_unique<LibsecretSecretStore>(service);
#else
    Q_UNUSED(service)
    qCWarning(lcOutput) << "4clip compilado sem libsecret: chaves e tokens ficam só em memória e somem ao fechar";
    return std::make_unique<MemorySecretStore>();
#endif
}

} // namespace

// Ferramenta de desenvolvimento: FOURCLIP_MEMORY_SECRETS=1 guarda os segredos só em memória. Serve
// para capturas e testes manuais sem tocar no cofre do sistema (o Keychain pede permissão a cada
// build novo).
std::unique_ptr<SecretStore> makeSystemSecretStore()
{
    if (qEnvironmentVariableIsSet("FOURCLIP_MEMORY_SECRETS"))
        return std::make_unique<MemorySecretStore>();
    // As 0.1.x (o app se chamava Airo) gravaram com o serviço "Airo": lidos e trazidos na hora.
    return std::make_unique<MigratingSecretStore>(makePlatformSecretStore(QStringLiteral("4clip")),
                                                  makePlatformSecretStore(QStringLiteral("Airo")));
}

} // namespace fourclip
