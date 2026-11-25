#include "AppController.h"

#include "AppPaths.h"
#include "OnAirWatch.h"
#include "QtUpdateNetwork.h"
#include "ScriptUpdateInstaller.h"
#include "UpdateController.h"

#include <QCoreApplication>
#include <QDir>
#include <QNetworkAccessManager>

namespace airo {

// Atualização do próprio Airo: feed assinado da release, download pedido pelo operador e troca
// ao fechar. "Algo no ar" é o mesmo do fechar o Airo (OnAirWatch): nada baixa nem instala então.
void AppController::createUpdates()
{
    const QString folder = AppPaths::dataFolder(QStringLiteral("updates"));
    m_updateNetwork = std::make_unique<QtUpdateNetwork>(new QNetworkAccessManager(this));
    m_updateInstaller = makeSystemUpdateInstaller(folder);
    m_updates = new UpdateController({m_settings, m_updateNetwork.get(), m_updateInstaller.get(),
                                      UpdateConfig::forThisBuild(), QDir(folder).filePath(QStringLiteral("downloads")),
                                      {}},
                                     this);
    m_updates->setOnAir(m_onAir->onAir());
    connect(m_onAir, &OnAirWatch::onAirChanged, m_updates, &UpdateController::setOnAir);
    connect(qApp, &QCoreApplication::aboutToQuit, m_updates, &UpdateController::applyOnQuit);
}

} // namespace airo
