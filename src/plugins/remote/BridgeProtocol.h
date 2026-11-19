#pragma once

#include <QtGlobal>

// Combinado fixo entre o Take e o SDK sobre o canal local de um plugin em processo separado.
//
// 1. O Take abre um QLocalServer só para o plugin e inicia o processo.
// 2. O Take escreve na entrada padrão do processo duas linhas: o nome do servidor e o token
//    (TokenBytes bytes aleatórios em hexadecimal). Depois fecha a entrada padrão.
// 3. O plugin conecta, manda o token numa linha e só então entrega o socket ao Qt Remote Objects.
// 4. O Take confere o token (tempo limite HandshakeTimeoutMs) e só então entrega o socket ao QtRO.
namespace take::plugin::bridge {

inline constexpr int TokenBytes = 32;
inline constexpr qint64 MaxTokenLineBytes = 128;
inline constexpr int HandshakeTimeoutMs = 5000;

} // namespace take::plugin::bridge
