#pragma once

#include "AiroPlugin.h"

namespace airo::plugin::sdk {

inline constexpr int ExitNoInvite = 2;
inline constexpr int ExitRefused = 3;

// O main de um plugin em processo separado. Cria a QCoreApplication se ainda não houver uma
// (crie antes uma QGuiApplication se o plugin precisar), lê o convite do Airo na entrada
// padrão, conecta, apresenta-se e chama plugin.activate() assim que o Airo aceita. Volta
// quando o Airo pede para sair (0) ou quando o canal cai.
int runPlugin(int argc, char **argv, AiroPlugin &plugin);

} // namespace airo::plugin::sdk
