#include "LegacyPluginDefaults.h"

#include <QSettings>
#include <QString>

namespace airo::LegacyPluginDefaults {

namespace {

// As mesmas chaves do PluginRegistry ("plugins/<id>/active") e do OnboardingController.
const QString PlacarActiveKey = QStringLiteral("plugins/io.airo.placar/active");
const QString WelcomeSeenKey = QStringLiteral("onboarding/welcomeSeen");

} // namespace

void keepPlacarActive(QSettings &settings)
{
    if (settings.contains(PlacarActiveKey) || !settings.value(WelcomeSeenKey, false).toBool())
        return;
    settings.setValue(PlacarActiveKey, true);
}

} // namespace airo::LegacyPluginDefaults
