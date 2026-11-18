#include "GoogleApp.h"

#include <QtGlobal>

namespace take {

namespace {

#ifdef TAKE_GOOGLE_CLIENT_ID
const QString BuildClientId = QStringLiteral(TAKE_GOOGLE_CLIENT_ID);
#else
const QString BuildClientId;
#endif

#ifdef TAKE_GOOGLE_CLIENT_SECRET
const QString BuildClientSecret = QStringLiteral(TAKE_GOOGLE_CLIENT_SECRET);
#else
const QString BuildClientSecret;
#endif

QString fromEnvironmentOr(const char *name, const QString &fallback)
{
    const QString value = qEnvironmentVariable(name).trimmed();
    return value.isEmpty() ? fallback : value;
}

} // namespace

GoogleEndpoints GoogleEndpoints::production()
{
    return {
        QUrl(QStringLiteral("https://accounts.google.com/o/oauth2/v2/auth")),
        QUrl(QStringLiteral("https://oauth2.googleapis.com/token")),
        QUrl(QStringLiteral("https://oauth2.googleapis.com/revoke")),
        QUrl(QStringLiteral("https://www.googleapis.com/drive/v3")),
        QUrl(QStringLiteral("https://www.googleapis.com/upload/drive/v3")),
    };
}

CloudMessage GoogleAppCredentials::problem() const
{
    if (isConfigured())
        return {};
    return CloudMessage::of("GoogleAppCredentials",
        QT_TRANSLATE_NOOP("GoogleAppCredentials", "Falta configurar o client ID do Google nesta versão do Take."));
}

GoogleAppCredentials GoogleAppCredentials::fromBuild()
{
    return {fromEnvironmentOr("TAKE_GOOGLE_CLIENT_ID", BuildClientId),
        fromEnvironmentOr("TAKE_GOOGLE_CLIENT_SECRET", BuildClientSecret)};
}

} // namespace take
