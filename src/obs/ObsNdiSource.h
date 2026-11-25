#pragma once

#include "Input.h"
#include "NdiAbi.h"

#include <obs.hpp>

namespace fourclip {

// A fonte da libobs de um input NDI: um tipo próprio do 4clip (`fourclip_ndi_source`, vídeo
// assíncrono e som) com um ObsNdiCapture dentro, e o contador de sinal (ObsSignalProbe), como o
// input Stream. Começa a receber ao ser criada: fora do ar continua chegando, pronta para o corte.
namespace ObsNdiSource {

// Id do tipo na libobs.
inline constexpr const char *Id = "fourclip_ndi_source";

// Registra o tipo com a tabela do runtime do NDI (nada se já existe: a libobs esquece os tipos a
// cada obs_startup). Só com o runtime pronto; sem registro, o input NDI vira placeholder
// (ObsSourceFactory). `api` precisa valer enquanto fontes forem criadas.
void registerType(const ndi::NdiApi &api);

// A fonte do input (NdiSource em Input::settings), com o contador de sinal. nullptr se o tipo não
// está registrado.
OBSSourceAutoRelease create(const Input &input);

// Luz da câmera de uma fonte deste tipo (outras fontes: sem efeito). Vale só para inputs com
// "Enviar tally para a câmera" ligado.
void setTally(obs_source_t *source, const ndi::Tally &tally);

} // namespace ObsNdiSource
} // namespace fourclip
