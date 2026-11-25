#pragma once

namespace fourclip {

// A que pedidos de rede do provedor um pedido pertence. cancel() do provedor (pausa do envio)
// só derruba os de Transfer, os do arquivo que está subindo. Control segue até o fim: testar
// conexão, desistir de um envio tirado da fila, apagar uma cópia errada.
enum class RequestLane { Transfer, Control };

} // namespace fourclip
