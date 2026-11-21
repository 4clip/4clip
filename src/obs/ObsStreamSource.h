#pragma once

#include "Input.h"
#include "ListenerPortProbe.h"

#include <obs.hpp>

#include <vector>

namespace take {

// A fonte da libobs de um input Stream: uma ffmpeg_source de rede (is_local_file=false) com o
// endereço, as opções e a espera de reconexão do StreamPlayback, e o contador de sinal
// (ObsSignalProbe). Começa a receber ao ser criada (close_when_inactive e restart_on_activate
// desligados): um stream fora do ar continua chegando, pronto para o corte.
namespace ObsStreamSource {

// Input que escuta numa porta já ocupada por outro programa, ou num endereço ("Escutar em") que
// não é deste computador (ListenerPortProbe): a fonte nasce parada, com o endereço guardado, e
// startIfListenable a liga quando der para escutar.
OBSSourceAutoRelease create(const Input &input, bool hardwareDecoding);

// A fonte espera a porta dela (criada com a porta ocupada ou o endereço ausente).
bool waitsForPort(obs_source_t *source);
// Confere porta e endereço de quem espera e, se Free, liga a fonte. Devolve o que achou (Free
// também para as fontes que não esperam, sem efeito nelas).
ListenerPortProbe::State startIfListenable(obs_source_t *source);

// O sinal caiu: se o input não reconecta sozinho (StreamPlayback::stopsWhenLost), a fonte para
// de tentar (fica sem endereço até "Reconectar" refazê-la). Sem efeito nas outras fontes.
void stopIfManual(obs_source_t *source);

// Fontes de stream prestes a sair (input refeito ou removido, prévia trocada), para esperar a
// libobs soltá-las de fato (`waitUntilReleased`) antes de abrir outra: a libobs destrói fontes
// numa thread própria, e um listener novo na mesma porta falharia enquanto o antigo a segura.
std::vector<OBSWeakSourceAutoRelease> watch(const std::vector<obs_source_t *> &sources);
void waitUntilReleased(const std::vector<OBSWeakSourceAutoRelease> &watched);

} // namespace ObsStreamSource
} // namespace take
