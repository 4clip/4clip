#include "PlatformDevices.h"

#include "ObsPlatformNames.h"

#include <QDir>
#include <QFile>

#include <obs.h>

#include <fcntl.h>
#include <linux/videodev2.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cstring>
#include <optional>

namespace fourclip {
namespace PlatformDevices {

namespace {

// As propriedades de um tipo de fonte, sem criar fonte nenhuma: a lista de telas (linux-capture)
// vem do próprio plugin, no formato que ele grava. Precisa da libobs iniciada e do plugin
// carregado; sem ele, vazio. As câmeras não passam por aqui (v4l2Camera).
template<typename ReadItem>
QList<DeviceInfo> listItems(const char *sourceType, const char *property, ReadItem readItem)
{
    obs_properties_t *properties = obs_get_source_properties(sourceType);
    if (!properties)
        return {};
    QList<DeviceInfo> result;
    obs_property_t *list = obs_properties_get(properties, property);
    const size_t count = list ? obs_property_list_item_count(list) : 0;
    for (size_t index = 0; index < count; ++index) {
        const QString value = readItem(list, index);
        if (value.isEmpty() || obs_property_list_item_disabled(list, index))
            continue;
        result.append({value, QString::fromUtf8(obs_property_list_item_name(list, index))});
    }
    obs_properties_destroy(properties);
    return result;
}

QString intItem(obs_property_t *list, size_t index)
{
    return QString::number(obs_property_list_item_int(list, index));
}

// Texto de um campo de tamanho fixo do V4L2 (pode vir sem o zero no fim).
template<size_t Size>
QString fixedText(const __u8 (&field)[Size])
{
    const char *text = reinterpret_cast<const char *>(field);
    return QString::fromUtf8(text, qsizetype(strnlen(text, Size)));
}

// A câmera do aparelho `path` como o linux-v4l2 da libobs a lista (v4l2_device_list): valor
// "/dev/videoN" e nome "placa (barramento)", só aparelhos que capturam vídeo. Lida direto do
// aparelho: as propriedades do plugin sem uma fonte (obs_get_source_properties) derrubam o 4clip,
// porque o plugin lê as configurações da fonte, que ali é nula.
std::optional<DeviceInfo> v4l2Camera(const QString &path)
{
    const int fd = ::open(QFile::encodeName(path).constData(), O_RDWR | O_NONBLOCK);
    if (fd < 0)
        return std::nullopt;
    v4l2_capability capability{};
    const bool answered = ::ioctl(fd, VIDIOC_QUERYCAP, &capability) == 0;
    ::close(fd);
    if (!answered)
        return std::nullopt;
    const __u32 caps = (capability.capabilities & V4L2_CAP_DEVICE_CAPS) ? capability.device_caps : capability.capabilities;
    if ((caps & V4L2_CAP_VIDEO_CAPTURE) == 0)
        return std::nullopt;
    return DeviceInfo{path, QStringLiteral("%1 (%2)").arg(fixedText(capability.card), fixedText(capability.bus_info))};
}

} // namespace

// `id` = caminho do aparelho em "device_id" (/dev/videoN), o mesmo valor que o plugin grava.
QList<DeviceInfo> cameras()
{
    QList<DeviceInfo> result;
    const QDir nodes(QStringLiteral("/sys/class/video4linux"));
    for (const QString &node : nodes.entryList({QStringLiteral("video*")}, QDir::AllEntries | QDir::NoDotAndDotDot, QDir::Name)) {
        if (const std::optional<DeviceInfo> camera = v4l2Camera(QStringLiteral("/dev/") + node))
            result.append(*camera);
    }
    return result;
}

QString defaultCameraId()
{
    const QList<DeviceInfo> all = cameras();
    return all.isEmpty() ? QString() : all.first().id;
}

// O V4L2 lista resoluções por formato de pixel e por aparelho aberto; sem essa lista a câmera
// fica na automática (o que o aparelho escolhe).
QStringList cameraResolutions(const QString &deviceId)
{
    Q_UNUSED(deviceId)
    return {};
}

QList<CameraInfo> scanCameras()
{
    QList<CameraInfo> result;
    for (const DeviceInfo &camera : cameras())
        result.append({camera, {}});
    return result;
}

// `id` = número da tela no servidor X, o "screen" do xshm_input.
QList<DeviceInfo> displays()
{
    return listItems(ObsPlatformNames::ScreenCapture, "screen", intItem);
}

QList<DeviceInfo> forKind(InputKind::Value kind)
{
    switch (kind) {
    case InputKind::Camera: return cameras();
    case InputKind::Screen: return displays();
    default: return {};
    }
}

} // namespace PlatformDevices
} // namespace fourclip
