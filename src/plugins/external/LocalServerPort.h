#pragma once

namespace fourclip::LocalServerPort {

// Uma porta TCP livre em 127.0.0.1 agora (o sistema escolhe), para o servidor local de um
// plugin com a permissão "localServer"; 0 se o sistema não deu nenhuma. O 4clip fecha a porta
// logo em seguida e a entrega ao processo (BridgeProtocol.h, LocalServerPortVariable); entre um
// e outro, outro programa poderia ocupá-la: aí o plugin não abre o servidor e a página não carrega.
int reserve();

} // namespace fourclip::LocalServerPort
