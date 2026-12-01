#include "AppMenuController.h"

#include "LogFolder.h"
#include "ThirdPartyNotices.h"

#include <QCoreApplication>
#include <QDesktopServices>

#include <utility>

// Vem do CMake (FOURCLIP_BUILD_ID, commit curto lido ao configurar): só este arquivo recompila
// quando o commit muda.
#ifndef FOURCLIP_BUILD_ID
#define FOURCLIP_BUILD_ID ""
#endif

namespace fourclip {

namespace {

AboutFacts runningAppFacts()
{
    const ThirdPartyNotices notices(QCoreApplication::applicationDirPath(), nullptr);
    return {QCoreApplication::applicationVersion(), QStringLiteral(FOURCLIP_BUILD_ID), notices.url(),
            QUrl::fromLocalFile(LogFolder::path())};
}

} // namespace

AppMenuController::AppMenuController(QObject *parent)
    : AppMenuController(runningAppFacts(), [](const QUrl &url) { return QDesktopServices::openUrl(url); }, parent)
{
}

AppMenuController::AppMenuController(AboutFacts facts, UrlOpener opener, QObject *parent)
    : QObject(parent)
    , m_facts(std::move(facts))
    , m_open(std::move(opener))
{
}

QUrl AppMenuController::website()
{
    return QUrl(QStringLiteral("https://4clip.io"));
}

void AppMenuController::setDialogOpen(bool open)
{
    if (m_dialogOpen == open)
        return;
    m_dialogOpen = open;
    emit dialogOpenChanged();
}

void AppMenuController::showAbout()
{
    emit aboutRequested();
}

bool AppMenuController::showPreferences()
{
    if (m_dialogOpen)
        return false;
    emit preferencesRequested();
    return true;
}

bool AppMenuController::showShortcuts()
{
    if (m_dialogOpen)
        return false;
    emit shortcutsRequested();
    return true;
}

void AppMenuController::quit()
{
    emit quitRequested();
}

bool AppMenuController::openWebsite()
{
    return m_open(website());
}

bool AppMenuController::openThirdPartyNotices()
{
    return noticesAvailable() && m_open(m_facts.noticesUrl);
}

bool AppMenuController::openLogsFolder()
{
    return !m_facts.logsUrl.isEmpty() && m_open(m_facts.logsUrl);
}

} // namespace fourclip
