#pragma once

#include "StillFrame.h"

#include <QSize>
#include <QString>

#include <obs.hpp>

#include <memory>

namespace fourclip {

// Fonte de vídeo da libobs que mostra a imagem de um StillFrame: o quadro dos plugins (Meu Hinário,
// Bíblia, Placar) e as imagens de Lista e Slides. A imagem chega pronta (desenhada ou lida fora da
// thread de vídeo) e o tick da libobs só a sobe para a GPU, numa textura reaproveitada enquanto o
// tamanho não muda.
//
// Por que não o image_source: ele lê o arquivo dentro do tick de vídeo (o obs_source_update de
// uma fonte de vídeo é adiado para lá) e, no notebook fraco, cada estrofe ou página nova atrasava
// quadros da transmissão. Por que não uma fonte assíncrona (obs_source_output_video): um quadro que
// chega enquanto a fonte não é desenhada sai no tick seguinte sem virar textura, e o input fora do
// ar perderia a troca.
namespace ObsFrameSource {

// `bounds`: imagens de arquivo maiores encolhem ao ler (vazio: tamanho original).
OBSSourceAutoRelease create(const QString &name, QSize bounds = {});
// A imagem da fonte, para trocar de qualquer thread; nullptr se `source` não é desta fonte.
std::shared_ptr<StillFrame> frameOf(obs_source_t *source);

} // namespace ObsFrameSource
} // namespace fourclip
