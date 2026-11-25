#pragma once

#include <QByteArray>
#include <QList>

namespace fourclip {

// Os bytes que vão dentro de um QR code em modo byte com correção de erro M (ISO/IEC 18004):
// cabeçalho, dados, terminador e enchimento, divididos em blocos, cada bloco com os códigos de
// Reed-Solomon, e os blocos intercalados na ordem em que o desenho os percorre. Só as versões
// 1 a MaxVersion (até 213 bytes): o link de pareamento cabe com folga. Domínio puro.
namespace QrCodewords {

inline constexpr int MinVersion = 1;
inline constexpr int MaxVersion = 10;

// A menor versão em que `data` cabe; 0 se não cabe em nenhuma até MaxVersion.
int versionFor(qsizetype dataBytes);
// Os bytes prontos para desenhar (dados e correção intercalados). Vazio se não cabe na versão.
QByteArray encode(const QByteArray &data, int version);

// Códigos de correção de `data` com `ecBytes` bytes (polinômio 0x11D, raízes α^0…). Exposto
// para os testes compararem com vetores conhecidos.
QByteArray reedSolomon(const QByteArray &data, int ecBytes);

} // namespace QrCodewords
} // namespace fourclip
