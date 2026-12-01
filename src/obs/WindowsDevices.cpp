#include "PlatformDevices.h"

#include "CameraResolution.h"
#include "ObsPlatformNames.h"

#include <obs.hpp>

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

namespace {

// As resoluções da lista "resolution" do win-dshow para a câmera `id`: o plugin preenche a lista
// pelos formatos do aparelho quando a câmera é escolhida nas propriedades (o callback de mudança
// de "video_device_id"), sem abrir a câmera.
QStringList deviceResolutions(const QString &id)
{
    obs_properties_t *properties = obs_get_source_properties(ObsPlatformNames::CameraTypes.front());
    if (!properties)
        return {};
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, ObsPlatformNames::CameraDeviceSetting, id.toUtf8().constData());
    obs_properties_apply_settings(properties, settings);
    QStringList result;
    obs_property_t *list = obs_properties_get(properties, "resolution");
    const size_t count = list ? obs_property_list_item_count(list) : 0;
    for (size_t index = 0; index < count; ++index)
        result.append(QString::fromUtf8(obs_property_list_item_string(list, index)));
    obs_properties_destroy(properties);
    return result;
}

} // namespace

QStringList cameraResolutions(const QString &deviceId)
{
    const QString id = deviceId == QLatin1String("default") ? defaultCameraId() : deviceId;
    if (id.isEmpty())
        return {};
    const QStringList offered = deviceResolutions(id);
    // Lista vazia (plugin de outra versão, aparelho sem formatos declarados): todas as conhecidas,
    // como antes; a que o aparelho recusar fica preta até o operador trocar.
    if (offered.isEmpty())
        return CameraResolution::known();
    QStringList result;
    for (const QString &resolution : CameraResolution::known()) {
        if (offered.contains(resolution))
            result.append(resolution);
    }
    return result;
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
