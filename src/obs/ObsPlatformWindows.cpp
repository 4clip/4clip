#include "ObsPlatform.h"

#include "CameraResolution.h"

#include <QCoreApplication>
#include <QStandardPaths>

namespace fourclip::ObsPlatform {

namespace {

// res_type do plugin win-dshow: a resolução escolhida, não a preferida do aparelho. Só com ela o
// plugin usa "frame_interval" e "video_format"; na preferida, o DirectShow abre o formato padrão
// do aparelho, que nas placas USB-HDMI e nas câmeras virtuais (Iriun) costuma ser o mais lento.
constexpr int DshowCustomResolution = 1;
// frame_interval: o FPS do canvas (o plugin escolhe o mais perto que o aparelho oferece).
constexpr long long DshowMatchOutputFps = -1;
// video_format: qualquer um que dê a resolução e o FPS pedidos (MJPEG, quando o YUY2 não dá).
constexpr int DshowAnyVideoFormat = 0;
// Canvas quando a libobs ainda não tem vídeo (não acontece com uma câmera sendo criada).
constexpr QSize FallbackCanvas(1920, 1080);

QSize canvasSize()
{
    obs_video_info video;
    if (!obs_get_video_info(&video))
        return FallbackCanvas;
    return {int(video.base_width), int(video.base_height)};
}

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
    obs_data_set_int(settings, "frame_interval", DshowMatchOutputFps);
    obs_data_set_int(settings, "video_format", DshowAnyVideoFormat);
    // O MJPEG das câmeras USB decodificado na placa de vídeo, como o vMix faz; sem placa que
    // decodifique, o plugin volta para a CPU sozinho.
    obs_data_set_bool(settings, "hw_decode", true);
}

QString automaticCameraResolution(const QStringList &supported)
{
    return CameraResolution::closestTo(canvasSize(), supported);
}

} // namespace fourclip::ObsPlatform
