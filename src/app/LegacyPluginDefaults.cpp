#include "LegacyPluginDefaults.h"

#include <QSettings>
#include <QString>

namespace airo::LegacyPluginDefaults {

namespace {

// As mesmas chaves do PluginRegistry ("plugins/<id>/active") e do OnboardingController.
const QString PlacarActiveKey = QStringLiteral("plugins/io.airo.placar/active");
const QString WelcomeSeenKey = QStringLiteral("onboarding/welcomeSeen");
// Gravada na primeira abertura desta versão em diante: a migração só olha as configurações
// anteriores a ela, nunca as de uma instalação nova que já abriu uma vez.
const QString PlacarCheckedKey = QStringLiteral("migrations/placarDefaultChecked");

} // namespace

void keepPlacarActive(QSettings &settings)
{
    if (settings.value(PlacarCheckedKey, false).toBool())
        return;
    settings.setValue(PlacarCheckedKey, true);
    if (settings.contains(PlacarActiveKey) || !settings.value(WelcomeSeenKey, false).toBool())
        return;
    settings.setValue(PlacarActiveKey, true);
}

} // namespace airo::LegacyPluginDefaults
