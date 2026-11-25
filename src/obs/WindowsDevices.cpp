#include "PlatformDevices.h"

#include "CameraResolution.h"
#include "ObsPlatformNames.h"

#include <obs.h>

namespace fourclip {
namespace PlatformDevices {

namespace {

// Valor de "monitor_id" que o win-capture põe na lista quando nenhum monitor foi escolhido.
constexpr const char *NoMonitor = "DUMMY";

// Os itens (texto, valor) de uma lista de strings das propriedades de um tipo de fonte, sem
// criar fonte nenhuma: as listas de câmeras e monitores vêm do próprio plugin, no formato que ele
// grava. Precisa da libobs iniciada e do plugin carregado; sem ele, vazio.
QList<DeviceInfo> listItems(const char *sourceType, const char *property)
{
    obs_properties_t *properties = obs_get_source_properties(sourceType);
    if (!properties)
        return {};
    QList<DeviceInfo> result;
    obs_property_t *list = obs_properties_get(properties, property);
    const size_t count = list ? obs_property_list_item_count(list) : 0;
    for (size_t index = 0; index < count; ++index) {
        const char *value = obs_property_list_item_string(list, index);
        if (!value || !*value || qstrcmp(value, NoMonitor) == 0 || obs_property_list_item_disabled(list, index))
            continue;
        result.append({QString::fromUtf8(value), QString::fromUtf8(obs_property_list_item_name(list, index))});
    }
    obs_properties_destroy(properties);
    return result;
}

} // namespace

QList<DeviceInfo> cameras()
{
    return listItems(ObsPlatformNames::CameraTypes.front(), ObsPlatformNames::CameraDeviceSetting);
}

QString defaultCameraId()
{
    const QList<DeviceInfo> all = cameras();
    return all.isEmpty() ? QString() : all.constFirst().id;
}

// O DirectShow só diz os formatos de uma câmera aberta: as resoluções conhecidas valem todas, e a
// que o aparelho recusar fica preta até o operador trocar (limitação do Windows por enquanto).
QStringList cameraResolutions(const QString &deviceId)
{
    const QString id = deviceId == QLatin1String("default") ? defaultCameraId() : deviceId;
    return id.isEmpty() ? QStringList() : CameraResolution::known();
}

QList<DeviceInfo> displays()
{
    return listItems(ObsPlatformNames::ScreenCapture, "monitor_id");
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
