#pragma once

#include "Engine.h"

#include <obs.hpp>

namespace take {

// Dono dos encoders do program (vídeo de obs_get_video() e AAC da mixagem pedida). Gravação, replay
// e o som do MultiCorder pegam daqui o mesmo encoder enquanto a codificação for igual, como o
// OBS faz com a gravação e o replay: codificar o mesmo program duas vezes gasta o motor de mídia
// do Mac à toa. A libobs aceita um encoder em várias saídas; o que ela não aceita é trocar o
// vídeo de um encoder já usado, por isso forgetVideo depois de obs_reset_video.
class ObsProgramEncoders
{
public:
    ObsProgramEncoders() = default;
    ObsProgramEncoders(const ObsProgramEncoders &) = delete;
    ObsProgramEncoders &operator=(const ObsProgramEncoders &) = delete;

    // Encoder de vídeo do program com `encoding`. Outra codificação pedida com o atual em uso
    // por uma saída: um encoder só para quem pediu (não dá para trocar o de quem está gravando).
    // nullptr se não há encoder para o codec.
    OBSEncoder video(const OutputEncoding &encoding);
    // AAC do program com `kbps` na mixagem `mix` (mesma regra do vídeo). A libobs fixa a
    // mixagem na criação: outra mixagem é outro encoder.
    OBSEncoder audio(int kbps, int mix);
    // O vídeo da libobs foi refeito: os encoders guardados apontam para o antigo. Quem ainda
    // segura um deles (uma saída parada) pega um novo no próximo início.
    void forgetVideo();

private:
    OBSEncoderAutoRelease m_video;
    OutputEncoding m_videoEncoding;
    OBSEncoderAutoRelease m_audio;
    int m_audioKbps = 0;
    int m_audioMix = AudioMixes::Master;
};

} // namespace take
