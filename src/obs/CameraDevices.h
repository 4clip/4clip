#pragma once

#include <QString>

namespace take {

// Id da câmera padrão do sistema (o mesmo `uniqueID` que o plugin de câmera da libobs
// usa na configuração "device"), ou vazio se não houver câmera.
QString defaultCameraDeviceId();

} // namespace take
