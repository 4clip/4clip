#include "PlatformDevices.h"

#include "ObsPlatformNames.h"

#include <obs.h>

namespace fourclip {
namespace PlatformDevices {

namespace {

// As propriedades de um tipo de fonte, sem criar fonte nenhuma: as listas de câmeras (linux-v4l2)
// e de telas (linux-capture) vêm do próprio plugin, no formato que ele grava. Precisa da libobs
// iniciada e do plugin carregado; sem ele, vazio.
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

QString stringItem(obs_property_t *list, size_t index)
{
    return QString::fromUtf8(obs_property_list_item_string(list, index));
}

QString intItem(obs_property_t *list, size_t index)
{
    return QString::number(obs_property_list_item_int(list, index));
}

} // namespace

// `id` = caminho do aparelho em "device_id" (/dev/v4l/by-id/... ou /dev/videoN).
QList<DeviceInfo> cameras()
{
    return listItems(ObsPlatformNames::CameraTypes.front(), ObsPlatformNames::CameraDeviceSetting, stringItem);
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
