#pragma once

#include "ScoreboardView.h"

#include <QImage>
#include <QSize>

namespace fourclip::placar {

// Tela cheia, opaca (fundo escuro sólido), para o intervalo e o fim de jogo: período no topo,
// nome completo dos times com a cor em bloco, pontos grandes e o relógio embaixo. Vôlei mostra
// os sets ganhos (bolinhas) e a lista dos sets fechados; pênaltis em linha própria.
// Medidas pensadas em 1920×1080 e escaladas pela altura.
class FullScreenPainter
{
public:
    static QImage render(const ScoreboardView &view, QSize size);
};

} // namespace fourclip::placar
