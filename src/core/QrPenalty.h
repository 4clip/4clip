#pragma once

namespace fourclip {

class QrCode;

// Penalidade de um QR code já com máscara (ISO/IEC 18004, 7.8.3): quanto menor, mais fácil de
// ler. O QrCode desenha com cada uma das 8 máscaras e fica com a de menor penalidade.
namespace QrPenalty {

// Soma das quatro regras: sequências de 5 ou mais módulos iguais numa linha ou coluna (3 + o que
// passar de 5), blocos 2×2 da mesma cor (3 cada), o padrão 1:1:3:1:1 com 4 claros de um lado
// (40 cada) e o desvio da proporção de escuros em relação a 50% (10 a cada 5%).
int of(const QrCode &code);

} // namespace QrPenalty
} // namespace fourclip
