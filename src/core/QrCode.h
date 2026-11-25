#pragma once

#include <QByteArray>

#include <optional>
#include <vector>

namespace fourclip {

// Um QR code (ISO/IEC 18004) em modo byte, correção de erro M, versões 1 a 10, feito no próprio
// 4clip (sem biblioteca de fora). Os bytes vêm do QrCodewords; aqui ficam o desenho dos padrões
// fixos (localizadores, temporização, alinhamento, formato e versão), o percurso em zigue-zague
// e a máscara, escolhida pela menor penalidade (QrPenalty), como manda a norma. Domínio puro:
// quem desenha na tela é o QrCodeView. Classe de valor.
class QrCode
{
public:
    static constexpr int MaskCount = 8;
    // Zona de silêncio recomendada ao redor do símbolo, em módulos.
    static constexpr int QuietZone = 4;

    // nullopt se `data` não cabe na versão 10 (213 bytes).
    static std::optional<QrCode> encode(const QByteArray &data);
    // Com uma máscara fixa (0–7), para testar cada uma.
    static std::optional<QrCode> encodeWithMask(const QByteArray &data, int mask);

    int version() const { return m_version; }
    int mask() const { return m_mask; }
    // Módulos por lado (21 na versão 1, 57 na 10).
    int size() const { return m_size; }
    // Fora do símbolo (zona de silêncio): claro.
    bool isDark(int x, int y) const;

private:
    QrCode(int version, int mask);

    void drawFunctionPatterns();
    void drawFinder(int centerX, int centerY);
    void drawAlignment(int centerX, int centerY);
    void drawTimingAndAlignments();
    void drawFormat(int mask);
    void drawVersion();
    void drawCodewords(const QByteArray &codewords);
    void applyMask(int mask);
    void setFunction(int x, int y, bool dark);
    std::size_t at(int x, int y) const { return std::size_t(y * m_size + x); }
    static std::optional<QrCode> build(const QByteArray &data, std::optional<int> mask);

    int m_version = 1;
    int m_mask = 0;
    int m_size = 21;
    std::vector<bool> m_dark;
    std::vector<bool> m_function; // padrões fixos: a máscara e os dados não mexem neles
};

} // namespace fourclip
