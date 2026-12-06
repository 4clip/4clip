#pragma once

#include "Engine.h"

#include <QList>
#include <QString>
#include <QStringList>

namespace fourclip {

// Câmeras e telas do sistema nos formatos que os plugins da libobs esperam. Uma implementação por
// sistema, escolhida no CMakeLists.txt: MacDevices.cpp (AVFoundation e CoreGraphics) e
// WindowsDevices.cpp (as listas dos próprios plugins win-dshow e win-capture).
// Listar não exige permissão; só abrir a captura exige.
namespace PlatformDevices {

// Uma câmera e as resoluções que ela aceita (as mesmas de cameraResolutions).
struct CameraInfo
{
    DeviceInfo device;
    QStringList resolutions;
};

// `id` = o que o plugin de câmera grava em "device" (macOS: uniqueID do AVCaptureDevice; Windows:
// "nome:caminho" do DirectShow em "video_device_id"). Dois aparelhos do mesmo modelo têm o mesmo
// nome e ids diferentes (o caminho do aparelho entra no id).
QList<DeviceInfo> cameras();
QString defaultCameraId();
// Resoluções (CameraResolution::known, sem a automática) que a câmera aceita; "default" é a câmera
// padrão. Câmera que não existe (desligada, de outro computador): vazio.
QStringList cameraResolutions(const QString &deviceId);
// Todas as câmeras com as resoluções de cada uma, numa leitura só (no Windows, uma enumeração do
// DirectShow para todas, em vez de uma por câmera). Pode rodar fora da thread do Qt (ObsCameraScan):
// inicia o COM da thread que chamar (Windows) e usa um autorelease pool próprio (macOS).
QList<CameraInfo> scanCameras();

// `id` = o monitor no formato do plugin de captura de tela (macOS: UUID em "display_uuid";
// Windows: id do monitor em "monitor_id").
QList<DeviceInfo> displays();

// Os dispositivos que um tipo de input usa (câmeras, telas); vazio para os outros tipos.
QList<DeviceInfo> forKind(InputKind::Value kind);

} // namespace PlatformDevices
} // namespace fourclip
