#include "AppController.h"

#include "AppPaths.h"
#include "AppPreferencesController.h"
#include "MediaFolder.h"
#include "OnAirWatch.h"
#include "QtUpdateNetwork.h"
#include "ScriptUpdateInstaller.h"
#include "SleepInhibitor.h"
#include "SystemColorScheme.h"
#include "UpdateController.h"

#include <QCoreApplication>
#include <QDir>
#include <QNetworkAccessManager>

namespace fourclip {

// O que é deste computador e não do preset: Configurações › Geral e a atualização do 4clip.

// Configurações › Geral. Confirmar ao fechar usa o mesmo "algo no ar" que trava o formato.
void AppController::createPreferences()
{
    m_sleepInhibitor = makeSystemSleepInhibitor();
    m_colorScheme = makeSystemColorScheme();
    m_preferences = new AppPreferencesController(
        {m_settings, m_sleepInhibitor.get(), m_onAir, MediaFolder::systemDefault(), m_colorScheme.get()}, this);
}

// Atualização do próprio 4clip: feed assinado da release, download pedido pelo operador e troca
// ao fechar. "Algo no ar" é o mesmo do fechar o 4clip (OnAirWatch): nada baixa nem instala então.
void AppController::createUpdates()
{
    const QString folder = AppPaths::dataFolder(QStringLiteral("updates"));
    m_updates = new UpdateController({m_settings, std::make_unique<QtUpdateNetwork>(new QNetworkAccessManager(this)),
                                      makeSystemUpdateInstaller(folder), UpdateConfig::forThisBuild(),
                                      QDir(folder).filePath(QStringLiteral("downloads")), {}},
                                     this);
    m_updates->setOnAir(m_onAir->onAir());
    connect(m_onAir, &OnAirWatch::onAirChanged, m_updates, &UpdateController::setOnAir);
    connect(qApp, &QCoreApplication::aboutToQuit, m_updates, &UpdateController::applyOnQuit);
}

} // namespace fourclip
