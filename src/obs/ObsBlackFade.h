#pragma once

#include "Project.h"

#include <obs.hpp>

namespace fourclip {

// O preto do FTB como fonte da libobs (canal do FTB no ObsProgramBus, sempre ligado): o nível anda
// no tick de vídeo (BlackFade), não num timer da thread do Qt. Antes, o QVariantAnimation da
// interface mudava a cor de um color_source a cada passo: com a interface travada no meio do fade,
// a transmissão ficava parada num cinza. Sem preto (nível 0), não desenha nada.
namespace ObsBlackFade {

OBSSourceAutoRelease create(const VideoFormat &format);
// Fade de 500 ms do nível atual até a tela preta (true) ou sem preto (false).
void fadeTo(obs_source_t *source, bool black);
// Formato novo do vídeo: o preto cobre o canvas inteiro.
void resize(obs_source_t *source, const VideoFormat &format);
// O nível agora (0 a 1), para os testes.
double level(obs_source_t *source);

} // namespace ObsBlackFade
} // namespace fourclip
