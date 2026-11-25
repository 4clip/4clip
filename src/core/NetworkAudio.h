#pragma once

#include "Input.h"

namespace fourclip {

// Som dos inputs que recebem pela rede: o Stream ("Receber o áudio do stream") e o NDI ("Receber
// o áudio da fonte") podem chegar só com a imagem. Domínio puro: o motor cala a fonte.
namespace NetworkAudio {

// false só para um input que recebe pela rede (InputKind::receivesFromNetwork) com o som da
// fonte desligado; os outros tipos, true. Cada tipo de rede guarda a opção nas suas settings.
bool received(const Input &input);

} // namespace NetworkAudio
} // namespace fourclip
