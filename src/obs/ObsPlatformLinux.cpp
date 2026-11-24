#include "ObsPlatform.h"

#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>

namespace airo::ObsPlatform {

namespace {

// Plugins e dados no layout da instalação da libobs (tools/fetch-libobs-linux.sh), que o AppImage
// repete em usr/: lib/, lib/obs-modules/core/ e share/obs/.
const QString LibrariesDir = QStringLiteral("../lib");
const QString PluginsDir = QStringLiteral("../lib/obs-modules/core");
const QString DataDir = QStringLiteral("../share/obs");

// Pasta a que as do layout são relativas: a do executável no AppImage. Num build de
// desenvolvimento a libobs não fica ao lado do executável, e sim no prefixo em que
// tools/fetch-libobs-linux.sh a instalou (AIRO_OBS_DEV_ROOT, a bin/ dele, do cmake/Libobs.cmake).
QDir baseDir()
{
    const QDir app(QCoreApplication::applicationDirPath());
#ifdef AIRO_OBS_DEV_ROOT
    if (!app.exists(PluginsDir))
        return QDir(QStringLiteral(AIRO_OBS_DEV_ROOT));
#endif
    return app;
}

// Câmeras V4L2: a resolução vai empacotada num inteiro de 64 bits (largura nos 32 altos), como o
// PACK64 do v4l2-helpers.h do plugin.
constexpr int PackShift = 32;
constexpr quint64 PackMask = 0xFFFFFFFF;
// Valor de "framerate" do linux-v4l2 que deixa o aparelho escolher.
constexpr int AnyFramerate = -1;

} // namespace

ObsRuntime::Paths installedPaths()
{
    const QDir base = baseDir();
    return {
        QDir::cleanPath(base.absoluteFilePath(LibrariesDir)),
        QDir::cleanPath(base.absoluteFilePath(PluginsDir)),
        QDir::cleanPath(base.absoluteFilePath(DataDir)),
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/obs-modules"),
    };
}

// A libobs acha os próprios dados em ../share/obs/libobs a partir do executável (AppImage) ou no
// prefixo em que foi instalada (build de desenvolvimento).
void addDataPaths(const ObsRuntime::Paths &) {}

QByteArray graphicsModule(const ObsRuntime::Paths &paths)
{
    return (paths.libraries + QStringLiteral("/libobs-opengl.so")).toUtf8();
}

ModuleFiles moduleFiles(const ObsRuntime::Paths &paths, const QString &name)
{
    return {(paths.plugins + QLatin1Char('/') + name + QStringLiteral(".so")).toUtf8(),
            (paths.data + QStringLiteral("/obs-modules/core/") + name).toUtf8()};
}

void setScreenCapture(obs_data_t *settings, const QString &display, bool showCursor)
{
    obs_data_set_int(settings, "screen", display.toInt());
    obs_data_set_bool(settings, "show_cursor", showCursor);
}

void setCameraResolution(obs_data_t *settings, QSize size)
{
    const quint64 packed = (quint64(size.width()) << PackShift) | (quint64(size.height()) & PackMask);
    obs_data_set_int(settings, "resolution", static_cast<long long>(packed));
    obs_data_set_int(settings, "framerate", AnyFramerate);
}

} // namespace airo::ObsPlatform
