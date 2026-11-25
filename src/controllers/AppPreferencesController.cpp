#include "AppPreferencesController.h"

#include "Logging.h"
#include "OnAirWatch.h"
#include "SleepInhibitor.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>

namespace fourclip {

namespace {

const QString MediaFolderKey = QStringLiteral("preferences/mediaFolder");
const QString ConfirmCloseKey = QStringLiteral("preferences/confirmClose");
const QString PreventSleepKey = QStringLiteral("preferences/preventSleep");

} // namespace

AppPreferencesController::AppPreferencesController(const Services &services, QObject *parent)
    : QObject(parent)
    , m_settings(services.settings)
    , m_sleep(services.sleep)
    , m_onAir(services.onAir)
    , m_folder(services.defaultMediaFolder)
    , m_theme(new ThemePreference(services.settings, services.colorScheme, this))
{
    Q_ASSERT(services.settings && services.sleep && services.onAir && services.colorScheme);
    m_folder.choose(m_settings->value(MediaFolderKey).toString());
    m_snapshot = readFolder();
    m_confirmClose = m_settings->value(ConfirmCloseKey, true).toBool();
    m_preventSleep = m_settings->value(PreventSleepKey, true).toBool();
    applySleep();
    m_closeNeedsConfirmation = closeNeedsConfirmation();
    connect(m_onAir, &OnAirWatch::onAirChanged, this, &AppPreferencesController::refreshCloseConfirmation);
}

void AppPreferencesController::setConfirmClose(bool on)
{
    if (on == m_confirmClose)
        return;
    m_confirmClose = on;
    m_settings->setValue(ConfirmCloseKey, on);
    emit confirmCloseChanged();
    refreshCloseConfirmation();
}

void AppPreferencesController::setPreventSleep(bool on)
{
    if (on == m_preventSleep)
        return;
    m_preventSleep = on;
    m_settings->setValue(PreventSleepKey, on);
    applySleep();
    emit preventSleepChanged();
}

void AppPreferencesController::chooseMediaFolder(const QUrl &folder)
{
    const QString path = folder.isLocalFile() ? folder.toLocalFile() : folder.toString();
    if (!MediaFolder::isUsable(path))
        return;
    m_folder.choose(path);
    m_settings->setValue(MediaFolderKey, path);
    refreshMediaFolder();
}

void AppPreferencesController::refreshMediaFolder()
{
    const Snapshot snapshot = readFolder();
    if (snapshot == m_snapshot)
        return;
    m_snapshot = snapshot;
    if (m_snapshot.missing)
        qCWarning(lcApp) << "Pasta de mídia não dá para usar (sumiu ou sem permissão):" << m_folder.chosen();
    emit mediaFolderChanged();
}

QUrl AppPreferencesController::startFolderFor(const QString &file) const
{
    const QFileInfo info(file);
    if (file.isEmpty() || !info.absoluteDir().exists())
        return QUrl::fromLocalFile(m_folder.path());
    return QUrl::fromLocalFile(info.absolutePath());
}

bool AppPreferencesController::closeNeedsConfirmation() const
{
    return m_confirmClose && !m_closeAllowed && m_onAir->onAir();
}

void AppPreferencesController::allowClose()
{
    m_closeAllowed = true;
    refreshCloseConfirmation();
}

void AppPreferencesController::refreshCloseConfirmation()
{
    const bool needs = closeNeedsConfirmation();
    if (needs == m_closeNeedsConfirmation)
        return;
    m_closeNeedsConfirmation = needs;
    emit closeNeedsConfirmationChanged();
}

AppPreferencesController::Snapshot AppPreferencesController::readFolder() const
{
    return {m_folder.path(), m_folder.label(), m_folder.missing(), m_folder.unreadable(), m_folder.freeGigabytes()};
}

// Liga ou solta a asserção ao vivo: vale enquanto o 4clip estiver aberto, não só no ar.
void AppPreferencesController::applySleep()
{
    if (m_preventSleep && !m_sleep->active())
        m_sleep->inhibit(QString::fromLatin1(SleepReason));
    else if (!m_preventSleep && m_sleep->active())
        m_sleep->release();
}

} // namespace fourclip
