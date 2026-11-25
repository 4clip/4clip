#pragma once

#include "FourclipPlugin.h"

namespace fourclip::plugin::sdk {

inline constexpr int ExitNoInvite = 2;
inline constexpr int ExitRefused = 3;

// O main de um plugin em processo separado. Cria a QCoreApplication se ainda não houver uma
// (crie antes uma QGuiApplication se o plugin precisar), lê o convite do 4clip na entrada
// padrão, conecta, apresenta-se e chama plugin.activate() assim que o 4clip aceita. Volta
// quando o 4clip pede para sair (0) ou quando o canal cai.
int runPlugin(int argc, char **argv, FourclipPlugin &plugin);

} // namespace fourclip::plugin::sdk
