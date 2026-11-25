#pragma once

#include "InputSignal.h"

#include <QString>

namespace fourclip {

// Porta UDP local de um input que escuta (SRT listener, udp://@, rist://@) já ocupada por outro
// programa. Sem esta checagem, a fonte ficaria "conectando" para sempre: o FFmpeg não consegue
// abrir a porta e tenta de novo calado.
//
// Só vale ANTES de o próprio 4clip abrir a porta (a fonte dele também a ocupa): os motores
// conferem ao criar a fonte e, enquanto ela espera, a cada RetryMs. A porta ocupada só vira
// InputSignal::PortInUse se continuar ocupada na conferência seguinte: a fonte anterior do
// próprio input ("Reconectar", troca de porta) pode levar um instante para soltá-la, e isso não é
// outro programa. O listener numa interface só ("Escutar em") também confere se o endereço existe
// neste computador (InputSignal::AddressMissing), com a mesma regra.
namespace ListenerPortProbe {

inline constexpr int RetryMs = 2000;

enum class State { Free, InUse, AddressMissing };

// Abre e fecha um socket UDP em `host`:`port` (host vazio = todas as interfaces), sem
// compartilhar: InUse se a porta já está em uso, AddressMissing se o endereço não é deste
// computador, Free no resto. "localhost" vale 127.0.0.1; outro nome (estudio.local) dá Free: só
// o libsrt o resolve, e a conferência não consulta DNS. No macOS, um programa em 0.0.0.0:p
// também ocupa IP:p; o contrário (programa só em IP:p, input em todas) pode passar como Free.
State check(const QString &host, int port);
// check em todas as interfaces == InUse.
bool inUse(int port);
// O estado de sinal de uma fonte que não pôde abrir: None (Free), PortInUse ou AddressMissing.
// Um só lugar para os dois motores (SimulatedSignals e ObsStreamSignals) dizerem o mesmo.
InputSignal::Value signalOf(State state);

} // namespace ListenerPortProbe
} // namespace fourclip
