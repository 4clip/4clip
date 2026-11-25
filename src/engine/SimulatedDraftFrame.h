#pragma once

#include "Input.h"

#include <QImage>
#include <QSize>

namespace fourclip {

// Quadro plausível da prévia do diálogo "Adicionar input" no motor simulado (sem libobs):
// imagens e títulos aparecem de verdade; câmera, tela, vídeo e slides viram um cartão com o
// tipo e a fonte escolhida, como o placeholder da grade.
namespace SimulatedDraftFrame {

QImage render(const Input &draft, QSize size);

} // namespace SimulatedDraftFrame
} // namespace fourclip
