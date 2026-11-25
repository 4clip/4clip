#pragma once

#include <QNetworkInterface>
#include <QString>

namespace fourclip {

// Nome da interface de rede que o operador reconhece. No macOS é o mesmo de Ajustes › Rede
// ("Wi-Fi", "Ethernet", "Thunderbolt Bridge"; SCNetworkInterfaceGetLocalizedDisplayName, no
// idioma do sistema), em vez do nome técnico (en0, en1). Nas outras plataformas, e para
// interfaces que o macOS não lista (lo0, utun), o humanReadableName do Qt.
QString networkInterfaceName(const QNetworkInterface &interface);

} // namespace fourclip
