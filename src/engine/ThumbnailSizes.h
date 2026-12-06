#pragma once

#include <QSize>

namespace fourclip {

// Tamanho de cada miniatura que o motor desenha fora da tela (ThumbnailHost). Os cartões da grade
// são pequenos; o preview e o program, não: com um painel ou diálogo aberto, as telas nativas
// dos monitores se suspendem e a miniatura ocupa o monitor inteiro. Pequena ali, ela sairia
// ampliada (borrada). As duas seguem a proporção do projeto, para não deformar um projeto vertical
// ou 4:3.
namespace ThumbnailSizes {

// Lado maior de cada miniatura (a largura num projeto deitado, a altura num vertical).
// Lados numa tela Retina (pixelRatio 2). Numa tela comum (1) a miniatura cai pela metade, até o
// mínimo: o cartão tem ~180 px lógicos. Copiar 4x mais pixels do que a tela mostra pesa numa GPU
// integrada (cada miniatura sai da GPU para a memória).
inline constexpr int CardSide = 320;
inline constexpr int MonitorSide = 1280; // ~o tamanho do monitor numa tela Retina
inline constexpr int MinCardSide = 192;
inline constexpr int MinMonitorSide = 640;
inline constexpr double ReferencePixelRatio = 2.0;
// A prévia do "Adicionar input" (DraftThumbnailKey) mostra o quadro numa caixa de ~270 px lógicos
// e não segue a densidade: a libobs reduz o quadro sem filtro de área, e a letra fina de um
// Hinário (quadro de 1920) reduzida mais de ~3 vezes perde traços. No tamanho do cartão (192 px
// numa tela comum) a letra saía picotada e ainda ampliada na caixa.
inline constexpr int DraftSide = 640;

// `key`: a chave do ThumbnailHost (input, ProgramThumbnailKey, PreviewThumbnailKey...).
// `pixelRatio`: devicePixelRatio da tela principal.
QSize forKey(int key, QSize canvas, double pixelRatio = ReferencePixelRatio);

} // namespace ThumbnailSizes
} // namespace fourclip
