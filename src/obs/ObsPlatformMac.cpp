// Compilado como Objective-C++ no macOS (os cabeçalhos da libobs usam `id`).
#include "ObsPlatform.h"

#include "CameraResolution.h"

#include "ObsCameraTypes.h"

#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>

namespace fourclip::ObsPlatform {

// Layout do OBS.app dentro do 4clip.app: Contents/Frameworks e Contents/PlugIns. Os dados da
// libobs vêm no libobs.framework, e os de cada plugin no próprio .plugin.
ObsRuntime::Paths installedPaths()
{
    const QDir contents(QCoreApplication::applicationDirPath() + QStringLiteral("/.."));
    return {
        contents.absoluteFilePath(QStringLiteral("Frameworks")),
        contents.absoluteFilePath(QStringLiteral("PlugIns")),
        {},
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/obs-modules"),
    };
}

void addDataPaths(const ObsRuntime::Paths &) {}

QByteArray graphicsModule(const ObsRuntime::Paths &paths)
{
    return (paths.libraries + QStringLiteral("/libobs-opengl.dylib")).toUtf8();
}

ModuleFiles moduleFiles(const ObsRuntime::Paths &paths, const QString &name)
{
    const QString bundle = paths.plugins + QLatin1Char('/') + name + QStringLiteral(".plugin/Contents");
    return {(bundle + QStringLiteral("/MacOS/") + name).toUtf8(), (bundle + QStringLiteral("/Resources")).toUtf8()};
}

void setScreenCapture(obs_data_t *settings, const QString &display, bool showCursor)
{
    obs_data_set_int(settings, "type", 0); // tela inteira
    obs_data_set_string(settings, "display_uuid", display.toUtf8().constData());
    obs_data_set_bool(settings, "show_cursor", showCursor);
}

void setCameraResolution(obs_data_t *settings, QSize size)
{
    obs_data_set_bool(settings, "use_preset", true);
    obs_data_set_string(settings, "preset", ObsCameraTypes::sessionPreset(size).toUtf8().constData());
}

QString automaticCameraResolution(const QStringList &)
{
    return CameraResolution::automatic();
}

} // namespace fourclip::ObsPlatform
