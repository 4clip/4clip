#include "ObsPlatform.h"

#include <QCoreApplication>
#include <QStandardPaths>

namespace fourclip::ObsPlatform {

namespace {

// res_type do plugin win-dshow: a resolução escolhida, não a preferida do aparelho.
constexpr int DshowCustomResolution = 1;

} // namespace

// Layout do zip do OBS ao lado do 4clip.exe (cmake/bundle-obs-windows.cmake): as DLLs na pasta do
// exe, os plugins em core/<plugin>/ e os efeitos da libobs em data/libobs/.
ObsRuntime::Paths installedPaths()
{
    const QString dir = QCoreApplication::applicationDirPath();
    return {
        dir,
        dir + QStringLiteral("/core"),
        dir + QStringLiteral("/data"),
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/obs-modules"),
    };
}

// A libobs do Windows procura data/libobs/ relativo à pasta atual (../../data, o layout do
// obs64.exe em bin/64bit). obs_add_data_path está marcada como obsoleta, mas é a forma de apontar
// outra pasta sem mudar a pasta atual do processo.
void addDataPaths(const ObsRuntime::Paths &paths)
{
    const QByteArray libobsData = (paths.data + QStringLiteral("/libobs/")).toUtf8();
#pragma warning(suppress : 4996)
    obs_add_data_path(libobsData.constData());
}

QByteArray graphicsModule(const ObsRuntime::Paths &paths)
{
    return (paths.libraries + QStringLiteral("/libobs-d3d11.dll")).toUtf8();
}

ModuleFiles moduleFiles(const ObsRuntime::Paths &paths, const QString &name)
{
    const QString dir = paths.plugins + QLatin1Char('/') + name;
    return {(dir + QLatin1Char('/') + name + QStringLiteral(".dll")).toUtf8(),
            (dir + QStringLiteral("/data")).toUtf8()};
}

void setScreenCapture(obs_data_t *settings, const QString &display, bool showCursor)
{
    obs_data_set_string(settings, "monitor_id", display.toUtf8().constData());
    obs_data_set_bool(settings, "capture_cursor", showCursor);
}

void setCameraResolution(obs_data_t *settings, QSize size)
{
    obs_data_set_int(settings, "res_type", DshowCustomResolution);
    const QString resolution = QStringLiteral("%1x%2").arg(size.width()).arg(size.height());
    obs_data_set_string(settings, "resolution", resolution.toUtf8().constData());
}

} // namespace fourclip::ObsPlatform
