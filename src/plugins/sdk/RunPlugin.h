#pragma once

#include "TakePlugin.h"

namespace take::plugin::sdk {

inline constexpr int ExitNoInvite = 2;
inline constexpr int ExitRefused = 3;

// O main de um plugin em processo separado. Cria a QCoreApplication se ainda não houver uma
// (crie antes uma QGuiApplication se o plugin precisar), lê o convite do Take na entrada
// padrão, conecta, apresenta-se e chama plugin.activate() assim que o Take aceita. Volta
// quando o Take pede para sair (0) ou quando o canal cai.
int runPlugin(int argc, char **argv, TakePlugin &plugin);

} // namespace take::plugin::sdk
