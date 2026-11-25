#pragma once

#include "Engine.h"

#include <QString>

#include <obs.hpp>

#include <initializer_list>

namespace fourclip {

// Encoders da libobs usados por gravação, MultiCorder e replay: escolhe o id (de preferência o
// de hardware do sistema, ObsPlatformNames::HardwareMarks) e cria com as mesmas configurações em todos.
namespace ObsEncoders {

// Id do encoder de vídeo do codec pedido; vazio se a libobs não tem nenhum.
QString videoEncoderId(RecordingTarget::Codec codec);
// O primeiro id da lista que a libobs conhece; vazio se nenhum.
QString firstAvailable(std::initializer_list<const char *> candidates);

// Encoder de vídeo com o codec e a taxa (ProRes: 422 Proxy), ligado a `video` (o vídeo do
// program ou o de um obs_view). nullptr se não há encoder para o codec.
OBSEncoderAutoRelease createVideo(const OutputEncoding &encoding, const char *name, video_t *video);
// O audio_t que uma saída na mixagem `mix` lê: na mixagem Master, o Master do 4clip
// (`masterAudio`, ObsMasterBus, depois do limiter); nos buses A–E, o áudio da libobs (sem limiter).
// `masterAudio` nulo: o Master cru da libobs, só para quem fica fora do limiter de propósito (o
// teste de desempenho, os testes). A regra mora só aqui: encoders e saídas em dispositivo usam.
audio_t *mixAudio(int mix, audio_t *masterAudio);
// AAC da mixagem `mix` (Master ou um bus; inválida: o Master), lendo mixAudio(mix, masterAudio).
// A libobs fixa a mixagem na criação do encoder: outra mixagem pede outro encoder. `masterAudio`
// é obrigatório de propósito: esquecê-lo passaria por fora do limiter sem aviso.
OBSEncoderAutoRelease createAudio(int kbps, int mix, const char *name, audio_t *masterAudio);

// Taxa que o vídeo vai ter de fato no formato atual da libobs. H.264 e HEVC seguem
// encoding.videoKbps (CBR); o ProRes ignora a taxa e cresce com a resolução e os quadros: a
// referência (45 Mb/s do 422 Proxy) é a de 1080p30, e um 2160p30 dá cerca de 4 vezes isso.
int expectedVideoKbps(const OutputEncoding &encoding);

} // namespace ObsEncoders

} // namespace fourclip
