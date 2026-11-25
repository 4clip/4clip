#include "UrlSchemeRegistration.h"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>

namespace fourclip::UrlSchemeRegistration {

namespace {

// No QSettings do registro, "." é o valor padrão da chave.
const QString DescriptionKey = QStringLiteral(".");
const QString ProtocolKey = QStringLiteral("URL Protocol");
const QString CommandKey = QStringLiteral("shell/open/command/.");
const QString Description = QStringLiteral("URL:4clip");

bool set(QSettings &settings, const QString &key, const QString &value)
{
    if (settings.contains(key) && settings.value(key).toString() == value)
        return false;
    settings.setValue(key, value);
    return true;
}

} // namespace

QString openCommand(const QString &executablePath)
{
    return QStringLiteral("\"%1\" \"%2\"").arg(QDir::toNativeSeparators(executablePath), QStringLiteral("%1"));
}

bool write(QSettings &classKey, const QString &executablePath)
{
    bool changed = set(classKey, DescriptionKey, Description);
    changed = set(classKey, ProtocolKey, QString()) || changed;
    changed = set(classKey, CommandKey, openCommand(executablePath)) || changed;
    return changed;
}

void registerForCurrentUser()
{
#ifdef Q_OS_WIN
    QSettings classKey(QLatin1String(WindowsClassKey), QSettings::NativeFormat);
    write(classKey, QCoreApplication::applicationFilePath());
#endif
}

} // namespace fourclip::UrlSchemeRegistration
