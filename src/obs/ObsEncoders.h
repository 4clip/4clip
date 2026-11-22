#pragma once

#include "Engine.h"

#include <QString>

#include <obs.hpp>

#include <initializer_list>

namespace take {

// Encoders da libobs usados por gravação, MultiCorder e replay: escolhe o id (de preferência o
// de hardware da Apple, VideoToolbox) e cria com as mesmas configurações em todos.
namespace ObsEncoders {

// Id do encoder de vídeo do codec pedido; vazio se a libobs não tem nenhum.
QString videoEncoderId(RecordingTarget::Codec codec);
// O primeiro id da lista que a libobs conhece; vazio se nenhum.
QString firstAvailable(std::initializer_list<const char *> candidates);

// Encoder de vídeo com o codec e a taxa (ProRes: 422 Proxy), ligado a `video` (o vídeo do
// program ou o de um obs_view). nullptr se não há encoder para o codec.
OBSEncoderAutoRelease createVideo(const OutputEncoding &encoding, const char *name, video_t *video);
// AAC da mixagem `mix` (Master ou um bus), ligado ao áudio da libobs. A libobs fixa a mixagem na
// criação do encoder: outra mixagem pede outro encoder. Mixagem inválida vira o Master.
OBSEncoderAutoRelease createAudio(int kbps, int mix, const char *name);

// Taxa que o vídeo vai ter de fato no formato atual da libobs. H.264 e HEVC seguem
// encoding.videoKbps (CBR); o ProRes ignora a taxa e cresce com a resolução e os quadros: a
// referência (45 Mb/s do 422 Proxy) é a de 1080p30, e um 2160p30 dá cerca de 4 vezes isso.
int expectedVideoKbps(const OutputEncoding &encoding);

} // namespace ObsEncoders

} // namespace take
