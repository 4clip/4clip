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
inline constexpr int CardSide = 320;
inline constexpr int MonitorSide = 1280; // ~o tamanho do monitor numa tela Retina

// `key`: a chave do ThumbnailHost (input, ProgramThumbnailKey, PreviewThumbnailKey...).
QSize forKey(int key, QSize canvas);

} // namespace ThumbnailSizes
} // namespace fourclip
