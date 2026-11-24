#pragma once

#include "ObsRuntime.h"

#include <QByteArray>
#include <QSize>
#include <QString>

#include <obs.h>

namespace airo {

// O que muda na libobs de um sistema para outro, além dos nomes de ObsPlatformNames.h: onde ficam
// os arquivos dela no pacote do Airo e as configurações das fontes de captura. Uma implementação
// por sistema (ObsPlatformMac.cpp, ObsPlatformWindows.cpp), escolhida no CMakeLists.txt.
namespace ObsPlatform {

struct ModuleFiles
{
    QByteArray binary; // a biblioteca do plugin
    QByteArray data;   // a pasta de dados dele (locale, efeitos)
};

// Pastas da libobs no pacote instalado (Airo.app no macOS; a pasta do Airo.exe no Windows).
ObsRuntime::Paths installedPaths();
// Antes de obs_startup: pastas de dados que a libobs não acha sozinha (no Windows, data/libobs).
void addDataPaths(const ObsRuntime::Paths &paths);
// Biblioteca do módulo gráfico (OpenGL no macOS, Direct3D 11 no Windows).
QByteArray graphicsModule(const ObsRuntime::Paths &paths);
// Arquivos de um plugin da libobs pelo nome (obs-ffmpeg).
ModuleFiles moduleFiles(const ObsRuntime::Paths &paths, const QString &name);

// Configurações da captura da tela inteira `display` (id de PlatformDevices::displays()).
void setScreenCapture(obs_data_t *settings, const QString &display, bool showCursor);
// Resolução fixa da câmera, no formato do plugin de câmera do sistema.
void setCameraResolution(obs_data_t *settings, QSize size);

} // namespace ObsPlatform
} // namespace airo
