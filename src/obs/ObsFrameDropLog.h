#pragma once

#include <cstdint>

namespace fourclip {

// Registra no log, a cada leitura (uma por segundo, com as estatísticas), os quadros que a
// libobs perdeu desde a anterior: atrasados no render (a thread de vídeo não terminou a tempo)
// e pulados na saída (o encoder ou a gravação não acompanharam). Com a hora do log dá para
// cruzar com o que o operador fazia (troca de estrofe, diálogo aberto, PowerPoint por cima).
class ObsFrameDropLog
{
public:
    void poll();

private:
    bool m_started = false;
    uint32_t m_lagged = 0;
    uint32_t m_skipped = 0;
};

} // namespace fourclip
