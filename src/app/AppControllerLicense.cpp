// Assinatura deste computador (App.license): servidor, licença no disco, token no cofre.
// Fora de AppController.cpp para a raiz de composição não crescer.
#include "AppController.h"

#include "AppPaths.h"
#include "FileLicenseStorage.h"
#include "HttpLicenseServer.h"
#include "LicenseController.h"
#include "Logging.h"
#include "SecretStore.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QNetworkAccessManager>

namespace fourclip {

void AppController::createLicense()
{
    const QUrl base = HttpLicenseServer::configuredBase();
    m_licenseServer = std::make_unique<HttpLicenseServer>(new QNetworkAccessManager(this), base);
    m_licenseStorage = std::make_unique<FileLicenseStorage>(
        AppPaths::dataFile(QStringLiteral("licensing"), QStringLiteral("license.json")));

    LicenseEnvironment env;
    env.server = m_licenseServer.get();
    env.secrets = m_secrets.get();
    env.storage = m_licenseStorage.get();
    env.clock = [] { return QDateTime::currentDateTimeUtc(); };
    env.machine = MachineIdentity::current();
    env.keys = LicenseKeys::builtIn();
    env.accountUrl = base.resolved(QUrl(QStringLiteral("/assinatura")));
    env.openUrl = [](const QUrl &url) {
        if (!QDesktopServices::openUrl(url))
            qCWarning(lcLicense) << "O navegador não abriu a página da conta:" << url.host();
    };
    m_license = new LicenseController(std::move(env), this);
    m_license->start();
}

} // namespace fourclip
