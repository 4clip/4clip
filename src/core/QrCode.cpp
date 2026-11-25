#include "QrCode.h"

#include "QrCodewords.h"
#include "QrPenalty.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <initializer_list>
#include <limits>

namespace fourclip {

namespace {

constexpr int ErrorLevelMBits = 0b00; // L = 01, M = 00, Q = 11, H = 10
constexpr int FormatGenerator = 0x537;
constexpr int FormatXorMask = 0x5412;
constexpr int VersionGenerator = 0x1F25;
constexpr int FirstVersionWithInfo = 7;

// Centros dos padrões de alinhamento por versão (anexo E da norma); a 1 não tem.
const std::array<std::initializer_list<int>, QrCodewords::MaxVersion> AlignmentCenters{{
    {},
    {6, 18},
    {6, 22},
    {6, 26},
    {6, 30},
    {6, 34},
    {6, 22, 38},
    {6, 24, 42},
    {6, 26, 46},
    {6, 28, 50},
}};

bool bitOf(int value, int bit)
{
    return ((value >> bit) & 1) != 0;
}

// `value` seguido do resto BCH dele pelo gerador de grau `degree`.
int bchCode(int value, int degree, int generator)
{
    int remainder = value;
    for (int step = 0; step < degree; ++step)
        remainder = (remainder << 1) ^ ((remainder >> (degree - 1)) * generator);
    return (value << degree) | remainder;
}

bool maskHides(int mask, int x, int y)
{
    switch (mask) {
    case 0: return (x + y) % 2 == 0;
    case 1: return y % 2 == 0;
    case 2: return x % 3 == 0;
    case 3: return (x + y) % 3 == 0;
    case 4: return (x / 3 + y / 2) % 2 == 0;
    case 5: return x * y % 2 + x * y % 3 == 0;
    case 6: return (x * y % 2 + x * y % 3) % 2 == 0;
    case 7: return ((x + y) % 2 + x * y % 3) % 2 == 0;
    }
    return false;
}

} // namespace

std::optional<QrCode> QrCode::encode(const QByteArray &data)
{
    return build(data, std::nullopt);
}

std::optional<QrCode> QrCode::encodeWithMask(const QByteArray &data, int mask)
{
    if (mask < 0 || mask >= MaskCount)
        return std::nullopt;
    return build(data, mask);
}

std::optional<QrCode> QrCode::build(const QByteArray &data, std::optional<int> mask)
{
    const int version = QrCodewords::versionFor(data.size());
    if (version == 0)
        return std::nullopt;
    QrCode unmasked(version, 0);
    unmasked.drawCodewords(QrCodewords::encode(data, version));
    std::optional<QrCode> best;
    int bestPenalty = std::numeric_limits<int>::max();
    for (int candidate = 0; candidate < MaskCount; ++candidate) {
        if (mask && *mask != candidate)
            continue;
        QrCode masked = unmasked;
        masked.applyMask(candidate);
        const int penalty = QrPenalty::of(masked);
        if (penalty < bestPenalty) {
            bestPenalty = penalty;
            best = masked;
        }
    }
    return best;
}

QrCode::QrCode(int version, int mask)
    : m_version(version)
    , m_mask(mask)
    , m_size(17 + 4 * version)
    , m_dark(std::size_t(m_size * m_size), false)
    , m_function(std::size_t(m_size * m_size), false)
{
    drawFunctionPatterns();
}

bool QrCode::isDark(int x, int y) const
{
    if (x < 0 || y < 0 || x >= m_size || y >= m_size)
        return false;
    return m_dark[at(x, y)];
}

void QrCode::drawFunctionPatterns()
{
    drawTimingAndAlignments();
    drawFinder(3, 3);
    drawFinder(m_size - 4, 3);
    drawFinder(3, m_size - 4);
    drawFormat(0); // reserva as posições; o formato certo entra com a máscara
    drawVersion();
}

// O quadrado 7×7 com o separador claro em volta (9×9, cortado na borda).
void QrCode::drawFinder(int centerX, int centerY)
{
    for (int dy = -4; dy <= 4; ++dy) {
        for (int dx = -4; dx <= 4; ++dx) {
            const int x = centerX + dx;
            const int y = centerY + dy;
            if (x < 0 || y < 0 || x >= m_size || y >= m_size)
                continue;
            const int ring = std::max(std::abs(dx), std::abs(dy));
            setFunction(x, y, ring != 2 && ring != 4);
        }
    }
}

void QrCode::drawAlignment(int centerX, int centerY)
{
    for (int dy = -2; dy <= 2; ++dy) {
        for (int dx = -2; dx <= 2; ++dx)
            setFunction(centerX + dx, centerY + dy, std::max(std::abs(dx), std::abs(dy)) != 1);
    }
}

// Linha e coluna 6 alternadas; alinhamentos em todas as combinações de centros, menos as três
// que cairiam sobre os localizadores.
void QrCode::drawTimingAndAlignments()
{
    for (int index = 0; index < m_size; ++index) {
        setFunction(6, index, index % 2 == 0);
        setFunction(index, 6, index % 2 == 0);
    }
    const std::initializer_list<int> &centers = AlignmentCenters.at(std::size_t(m_version - 1));
    const int last = int(centers.size()) - 1;
    for (int row = 0; row <= last; ++row) {
        for (int column = 0; column <= last; ++column) {
            const bool onFinder = (row == 0 && column == 0) || (row == 0 && column == last)
                || (row == last && column == 0);
            if (!onFinder)
                drawAlignment(*(centers.begin() + column), *(centers.begin() + row));
        }
    }
}

// 15 bits (nível de correção e máscara, com BCH e a máscara fixa da norma), em duas cópias:
// em volta do localizador de cima à esquerda e dividida entre os outros dois.
void QrCode::drawFormat(int mask)
{
    const int bits = bchCode((ErrorLevelMBits << 3) | mask, 10, FormatGenerator) ^ FormatXorMask;
    for (int bit = 0; bit <= 5; ++bit)
        setFunction(8, bit, bitOf(bits, bit));
    setFunction(8, 7, bitOf(bits, 6));
    setFunction(8, 8, bitOf(bits, 7));
    setFunction(7, 8, bitOf(bits, 8));
    for (int bit = 9; bit < 15; ++bit)
        setFunction(14 - bit, 8, bitOf(bits, bit));
    for (int bit = 0; bit < 8; ++bit)
        setFunction(m_size - 1 - bit, 8, bitOf(bits, bit));
    for (int bit = 8; bit < 15; ++bit)
        setFunction(8, m_size - 15 + bit, bitOf(bits, bit));
    setFunction(8, m_size - 8, true); // o módulo escuro fixo
}

// Da versão 7 em diante: 18 bits (versão com BCH), em dois blocos 6×3 junto aos localizadores.
void QrCode::drawVersion()
{
    if (m_version < FirstVersionWithInfo)
        return;
    const int bits = bchCode(m_version, 12, VersionGenerator);
    for (int bit = 0; bit < 18; ++bit) {
        const int a = m_size - 11 + bit % 3;
        const int b = bit / 3;
        setFunction(a, b, bitOf(bits, bit));
        setFunction(b, a, bitOf(bits, bit));
    }
}

// Colunas de duas em duas, da direita para a esquerda, subindo e descendo (pula a coluna 6, da
// temporização). Módulos que sobram depois dos bytes (bits de resto) ficam claros.
void QrCode::drawCodewords(const QByteArray &codewords)
{
    const qsizetype totalBits = codewords.size() * 8;
    qsizetype next = 0;
    for (int right = m_size - 1; right >= 1; right -= 2) {
        if (right == 6)
            right = 5;
        const bool upward = ((right + 1) & 2) == 0;
        for (int step = 0; step < m_size; ++step) {
            const int y = upward ? m_size - 1 - step : step;
            for (int x = right; x >= right - 1; --x) {
                if (m_function[at(x, y)] || next >= totalBits)
                    continue;
                const auto byte = static_cast<unsigned char>(codewords.at(next / 8));
                m_dark[at(x, y)] = bitOf(byte, 7 - int(next % 8));
                ++next;
            }
        }
    }
}

void QrCode::applyMask(int mask)
{
    m_mask = mask;
    for (int y = 0; y < m_size; ++y) {
        for (int x = 0; x < m_size; ++x) {
            if (!m_function[at(x, y)] && maskHides(mask, x, y))
                m_dark[at(x, y)] = !m_dark[at(x, y)];
        }
    }
    drawFormat(mask);
}

void QrCode::setFunction(int x, int y, bool dark)
{
    m_dark[at(x, y)] = dark;
    m_function[at(x, y)] = true;
}

} // namespace fourclip
