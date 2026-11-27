#include "QtMicrophoneAccess.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QPermissions>
#include <QUrl>

#if defined(Q_OS_MACOS)
#include <CoreFoundation/CoreFoundation.h>
#endif

namespace fourclip {

namespace {

// Sem a frase de uso no Info.plist (testes, binário fora do .app) o Qt não tem como perguntar e
// responde "negado". Aí quem decide é o próprio sistema, quando a libobs abrir o microfone.
bool canAsk()
{
#if defined(Q_OS_MACOS)
    return CFBundleGetValueForInfoDictionaryKey(CFBundleGetMainBundle(), CFSTR("NSMicrophoneUsageDescription"));
#else
    return true;
#endif
}

} // namespace

MicrophoneAccess::Status QtMicrophoneAccess::status() const
{
    if (!canAsk())
        return Status::Granted;
    switch (qApp->checkPermission(QMicrophonePermission{})) {
    case Qt::PermissionStatus::Granted: return Status::Granted;
    case Qt::PermissionStatus::Denied: return Status::Denied;
    case Qt::PermissionStatus::Undetermined: break;
    }
    return Status::Undetermined;
}

void QtMicrophoneAccess::request()
{
    if (!canAsk())
        return;
    qApp->requestPermission(QMicrophonePermission{}, this, [this](const QPermission &) { emit changed(); });
}

void QtMicrophoneAccess::openSystemSettings()
{
#if defined(Q_OS_MACOS)
    QDesktopServices::openUrl(
        QUrl(QStringLiteral("x-apple.systempreferences:com.apple.preference.security?Privacy_Microphone")));
#elif defined(Q_OS_WIN)
    QDesktopServices::openUrl(QUrl(QStringLiteral("ms-settings:privacy-microphone")));
#endif
}

} // namespace fourclip
