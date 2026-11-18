#pragma once

#include "Engine.h"

#include <QList>
#include <QString>

namespace take {

// Dispositivos do macOS nos formatos que os plugins da libobs esperam.
// Listar não exige permissão; só abrir a captura exige.
namespace MacDevices {

// `id` = uniqueID do AVCaptureDevice (configuração "device" do plugin de câmera).
QList<DeviceInfo> cameras();
QString defaultCameraId();

// `id` = UUID do monitor (configuração "display_uuid" do plugin de captura de tela).
QList<DeviceInfo> displays();

// Os dispositivos que um tipo de input usa (câmeras, telas); vazio para os outros tipos.
QList<DeviceInfo> forKind(InputKind::Value kind);

} // namespace MacDevices
} // namespace take
