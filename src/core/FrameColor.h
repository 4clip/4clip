#pragma once

#include <QColor>
#include <QImage>
#include <QPointF>

namespace fourclip {

// Cor de um ponto de um quadro de vídeo, para o conta-gotas do chroma key. A média de um
// quadradinho em volta do ponto, não um pixel só: o ruído da câmera e a compressão fariam o
// verde "escolhido" variar a cada clique.
namespace FrameColor {

inline constexpr int SampleRadius = 2; // 5×5 pixels

// `point` em fração do quadro (0 a 1 nos dois eixos). Cor inválida se o quadro é vazio ou o
// ponto está fora dele.
QColor sample(const QImage &frame, QPointF point, int radius = SampleRadius);

// "#1FA34A" (o formato da cor da chave no preset).
QString hex(const QColor &color);

} // namespace FrameColor
} // namespace fourclip
