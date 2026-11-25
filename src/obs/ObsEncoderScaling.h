#pragma once

#include <obs.hpp>

namespace fourclip {

// Transmissão em outra resolução que a do program (720p de um projeto 1080p): o encoder
// redimensiona na GPU com o filtro do preset (Configurações › Vídeo e saída › Processamento),
// o mesmo dos itens das cenas (ObsScaleFilter). A libobs cria um vídeo só para o encoder
// (obs_encoder_set_gpu_scale_type) e o solta quando ele para.
namespace ObsEncoderScaling {

// Chamar com o encoder já ligado ao vídeo (obs_encoder_set_video) e antes de iniciar: a libobs
// ignora depois. Tamanho igual ao do vídeo, ou inválido, deixa o encoder sem escala nenhuma.
void apply(obs_encoder_t *encoder, int width, int height, obs_scale_type filter);

} // namespace ObsEncoderScaling
} // namespace fourclip
