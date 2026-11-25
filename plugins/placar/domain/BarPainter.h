#pragma once

#include "ScoreboardLook.h"
#include "ScoreboardView.h"

#include <QImage>
#include <QRect>
#include <QSize>

namespace fourclip::placar {

// A barra no topo, transparente fora da caixa, para overlay: faixa de cor do time, sigla,
// pontos, relógio, acréscimos e período numa linha (vôlei: duas linhas, sets e pontos do set).
// Medidas pensadas em 1920×1080 e escaladas pela altura: margem de 96 px nas laterais e 54 px
// no topo (5%), linha de 64 px.
class BarPainter
{
public:
    static constexpr int ReferenceHeight = 1080;
    static constexpr int SideMargin = 96;
    static constexpr int TopMargin = 54;
    static constexpr int RowHeight = 64;
    static constexpr int SetRowHeight = 44; // vôlei: duas linhas

    // Onde a caixa fica na imagem de tamanho `size`.
    static QRect box(const ScoreboardView &view, ScoreboardLook::Corner corner, QSize size);
    static QImage render(const ScoreboardView &view, ScoreboardLook::Corner corner, QSize size);
};

} // namespace fourclip::placar
