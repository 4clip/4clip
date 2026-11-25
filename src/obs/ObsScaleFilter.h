#pragma once

#include "VideoProcessing.h"

#include <obs.hpp>

namespace fourclip {

// Qualidade de redimensionamento do preset (Configurações › Vídeo e saída › Processamento) na
// libobs. O redimensionamento acontece nos itens das cenas (a câmera 720p enquadrada num projeto
// 1080p, o zoom da aba Posição), não no obs_video_info: lá o scale_type só vale quando a saída
// tem tamanho diferente da base, e o 4clip usa as duas iguais. Trocar o filtro não refaz o
// vídeo nem as fontes. A transmissão em outra resolução usa o mesmo filtro no encoder
// (ObsEncoderScaling).
namespace ObsScaleFilter {

obs_scale_type fromQuality(VideoProcessing::ScaleQuality quality);
// Todos os itens da cena (sem entrar nas cenas aninhadas: cada uma recebe o seu).
void apply(obs_scene_t *scene, obs_scale_type filter);

} // namespace ObsScaleFilter
} // namespace fourclip
