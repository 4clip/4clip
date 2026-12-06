#include "PlatformDevices.h"

#include "CameraResolution.h"
#include "ObsPlatformNames.h"

#include <obs.hpp>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <objbase.h>

namespace fourclip {
namespace PlatformDevices {

namespace {

// Valor de "monitor_id" que o win-capture põe na lista quando nenhum monitor foi escolhido.
constexpr const char *NoMonitor = "DUMMY";
// Lista de resoluções do win-dshow, preenchida quando uma câmera é escolhida nas propriedades.
constexpr const char *ResolutionList = "resolution";

// COM da thread que lê os aparelhos: o win-dshow enumera pelo DirectShow (CoCreateInstance), e as
// threads do QThreadPool não iniciam o COM (sem ele, a lista viria vazia). Apartamento de thread
// única, como a thread de captura do próprio win-dshow: os filtros são criados ali mesmo, sem
// passar pela thread da interface. Thread já iniciada em outro modelo: não muda nada.
class ComApartment
{
public:
    ComApartment()
        : m_started(SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
    { }
    ~ComApartment()
    {
        if (m_started)
            CoUninitialize();
    }
    ComApartment(const ComApartment &) = delete;
    ComApartment &operator=(const ComApartment &) = delete;

private:
    bool m_started = false;
};

// Os itens (texto, valor) de uma lista de strings das propriedades, no formato que o plugin
// grava. Item desligado (aparelho gravado que sumiu) e o "nenhum monitor" ficam de fora.
// Nenhum item é juntado por nome: duas placas iguais vêm como dois itens de mesmo texto.
QList<DeviceInfo> itemsOf(obs_properties_t *properties, const char *property)
{
    QList<DeviceInfo> result;
    obs_property_t *list = obs_properties_get(properties, property);
    const size_t count = list ? obs_property_list_item_count(list) : 0;
    for (size_t index = 0; index < count; ++index) {
        const char *value = obs_property_list_item_string(list, index);
        if (!value || !*value || qstrcmp(value, NoMonitor) == 0 || obs_property_list_item_disabled(list, index))
            continue;
        result.append({QString::fromUtf8(value), QString::fromUtf8(obs_property_list_item_name(list, index))});
    }
    return result;
}

// A lista de um tipo de fonte, sem criar fonte nenhuma: as listas de câmeras e monitores vêm do
// próprio plugin. Precisa da libobs iniciada e do plugin carregado; sem ele, vazio.
QList<DeviceInfo> listItems(const char *sourceType, const char *property)
{
    obs_properties_t *properties = obs_get_source_properties(sourceType);
    if (!properties)
        return {};
    const QList<DeviceInfo> result = itemsOf(properties, property);
    obs_properties_destroy(properties);
    return result;
}

// As resoluções da lista "resolution" do win-dshow para a câmera `id`: o plugin preenche a lista
// pelos formatos do aparelho quando a câmera é escolhida (o callback de mudança de
// "video_device_id"), sem abrir a câmera e sem enumerar de novo (usa os aparelhos que
// obs_get_source_properties já leu). Dá para repetir nas mesmas propriedades com outra câmera.
QStringList resolutionsIn(obs_properties_t *properties, const QString &id)
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, ObsPlatformNames::CameraDeviceSetting, id.toUtf8().constData());
    obs_properties_apply_settings(properties, settings);
    QStringList result;
    obs_property_t *list = obs_properties_get(properties, ResolutionList);
    const size_t count = list ? obs_property_list_item_count(list) : 0;
    for (size_t index = 0; index < count; ++index)
        result.append(QString::fromUtf8(obs_property_list_item_string(list, index)));
    return result;
}

// Das que o aparelho oferece, as que o 4clip sabe pedir. Lista vazia (plugin de outra versão,
// aparelho sem formatos declarados): todas as conhecidas, como antes; a que o aparelho recusar
// fica preta até o operador trocar.
QStringList supportedOf(const QStringList &offered)
{
    if (offered.isEmpty())
        return CameraResolution::known();
    QStringList result;
    for (const QString &resolution : CameraResolution::known()) {
        if (offered.contains(resolution))
            result.append(resolution);
    }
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

QStringList cameraResolutions(const QString &deviceId)
{
    const QString id = deviceId == QLatin1String("default") ? defaultCameraId() : deviceId;
    if (id.isEmpty())
        return {};
    obs_properties_t *properties = obs_get_source_properties(ObsPlatformNames::CameraTypes.front());
    if (!properties)
        return {};
    const QStringList offered = resolutionsIn(properties, id);
    obs_properties_destroy(properties);
    return supportedOf(offered);
}

// Uma obs_get_source_properties só (a enumeração do DirectShow: abre cada aparelho, lê os
// formatos e enumera o áudio) para a lista e as resoluções de todas as câmeras.
QList<CameraInfo> scanCameras()
{
    const ComApartment com;
    obs_properties_t *properties = obs_get_source_properties(ObsPlatformNames::CameraTypes.front());
    if (!properties)
        return {};
    QList<CameraInfo> result;
    for (const DeviceInfo &camera : itemsOf(properties, ObsPlatformNames::CameraDeviceSetting))
        result.append({camera, supportedOf(resolutionsIn(properties, camera.id))});
    obs_properties_destroy(properties);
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
