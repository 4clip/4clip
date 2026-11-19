#pragma once

namespace take {

// Porta UDP local de um input que escuta (SRT listener, udp://@, rist://@) já ocupada por outro
// programa. Sem esta checagem, a fonte ficaria "conectando" para sempre: o FFmpeg não consegue
// abrir a porta e tenta de novo calado.
//
// Só vale ANTES de o próprio Take abrir a porta (a fonte dele também a ocupa): os motores
// conferem ao criar a fonte e, enquanto ela espera, a cada RetryMs. A porta ocupada só vira
// InputSignal::PortInUse se continuar ocupada na conferência seguinte: a fonte anterior do
// próprio input ("Reconectar", troca de porta) pode levar um instante para soltá-la, e isso não é
// outro programa.
namespace ListenerPortProbe {

inline constexpr int RetryMs = 2000;

// true quando abrir um socket UDP na porta (em todas as interfaces, sem compartilhar) falha
// por ela já estar em uso.
bool inUse(int port);

} // namespace ListenerPortProbe
} // namespace take
