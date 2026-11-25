#include "OnboardingController.h"

#include "Logging.h"

#include <QSettings>

namespace fourclip {

namespace {

const QString ShowOnStartupKey = QStringLiteral("onboarding/showOnStartup");
const QString WelcomeSeenKey = QStringLiteral("onboarding/welcomeSeen");
const QString TourCompletedKey = QStringLiteral("onboarding/tourCompleted");

} // namespace

OnboardingController::OnboardingController(QSettings *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    Q_ASSERT(settings);
    m_showOnStartup = settings->value(ShowOnStartupKey, true).toBool();
    m_welcomeSeen = settings->value(WelcomeSeenKey, false).toBool();
    m_tourCompleted = settings->value(TourCompletedKey, false).toBool();
}

void OnboardingController::setShowOnStartup(bool on)
{
    if (m_showOnStartup == on)
        return;
    m_showOnStartup = on;
    store(ShowOnStartupKey, on);
    emit showOnStartupChanged();
}

void OnboardingController::markWelcomeSeen()
{
    if (m_welcomeSeen)
        return;
    m_welcomeSeen = true;
    store(WelcomeSeenKey, true);
    emit welcomeSeenChanged();
}

void OnboardingController::markTourCompleted()
{
    if (m_tourCompleted)
        return;
    m_tourCompleted = true;
    store(TourCompletedKey, true);
    emit tourCompletedChanged();
}

void OnboardingController::store(const QString &key, bool value)
{
    if (!m_settings)
        return;
    m_settings->setValue(key, value);
    qCDebug(lcApp) << "Boas-vindas:" << key << value;
}

} // namespace fourclip
