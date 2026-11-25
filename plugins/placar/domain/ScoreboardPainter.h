#pragma once

#include "ScoreboardLook.h"
#include "ScoreboardView.h"

#include <QImage>
#include <QSize>

namespace fourclip::placar {

// Desenha o placar em QImage: barra (ARGB transparente) ou tela cheia (opaca). Usado no quadro
// PNG (sem obs-browser), na prévia do "Adicionar input" e no quadro que fica se o plugin for
// desligado. Só escolhe o desenho; cada modelo é uma classe.
class ScoreboardPainter
{
public:
    static QImage render(const ScoreboardView &view, const ScoreboardLook &look, QSize size);
};

} // namespace fourclip::placar
