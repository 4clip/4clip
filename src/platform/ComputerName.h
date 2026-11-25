#pragma once

#include <QString>

namespace fourclip {

// Nome deste computador para os aparelhos da rede (anúncio mDNS, hello e state da API, QR do
// pareamento). No macOS é o nome amigável de Ajustes › Geral › Sobre ("MacBook da mídia",
// SCDynamicStoreCopyComputerName), o mesmo que o Finder e o AirDrop mostram; nas outras
// plataformas (e se o macOS não responder), o nome de rede da máquina (QSysInfo::machineHostName).
QString computerName();

} // namespace fourclip
