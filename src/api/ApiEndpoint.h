#pragma once

#include <QString>

namespace fourclip {

// Onde os aparelhos da rede encontram este 4clip: o IP na rede local, as portas dos servidores
// que estão de fato ligados (0 = desligado ou porta ocupada) e o nome do computador. O mesmo
// para o QR do pareamento, o anúncio mDNS e o hello/state da API.
struct ApiEndpoint
{
    QString host;
    int webSocketPort = 0;
    int httpPort = 0;
    QString name;

    bool operator==(const ApiEndpoint &) const = default;
};

} // namespace fourclip
