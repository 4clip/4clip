#include "QrCodewords.h"

#include <algorithm>
#include <array>
#include <vector>

namespace fourclip::QrCodewords {

namespace {

constexpr int ModeByte = 0b0100;
constexpr int ModeBits = 4;
constexpr int GfPolynomial = 0x11D;
constexpr std::array<unsigned char, 2> PadBytes{0xEC, 0x11};

// Blocos da correção M de cada versão (tabela 9 da ISO/IEC 18004): bytes de correção por bloco
// e os dois grupos de blocos (quantos e quantos bytes de dados cada um).
struct BlockLayout
{
    int ecPerBlock;
    int shortBlocks;
    int shortDataBytes;
    int longBlocks; // cada um com shortDataBytes + 1
};

constexpr std::array<BlockLayout, MaxVersion> LayoutM{{
    {10, 1, 16, 0},
    {16, 1, 28, 0},
    {26, 1, 44, 0},
    {18, 2, 32, 0},
    {24, 2, 43, 0},
    {16, 4, 27, 0},
    {18, 4, 31, 0},
    {22, 2, 38, 2},
    {22, 3, 36, 2},
    {26, 4, 43, 1},
}};

const BlockLayout &layoutOf(int version)
{
    return LayoutM.at(std::size_t(version - 1));
}

int dataBytesOf(int version)
{
    const BlockLayout &layout = layoutOf(version);
    return layout.shortBlocks * layout.shortDataBytes + layout.longBlocks * (layout.shortDataBytes + 1);
}

// Até a versão 9 o tamanho vai em 8 bits; da 10 em diante, em 16.
int countBits(int version)
{
    return version < 10 ? 8 : 16;
}

class BitBuffer
{
public:
    void append(int value, int bits)
    {
        for (int bit = bits - 1; bit >= 0; --bit)
            m_bits.push_back(((value >> bit) & 1) != 0);
    }
    qsizetype size() const { return qsizetype(m_bits.size()); }
    QByteArray toBytes() const
    {
        QByteArray bytes(size() / 8, '\0');
        for (std::size_t index = 0; index < m_bits.size(); ++index) {
            if (m_bits[index])
                bytes[qsizetype(index / 8)] = char(bytes.at(qsizetype(index / 8)) | (0x80 >> (index % 8)));
        }
        return bytes;
    }

private:
    std::vector<bool> m_bits;
};

// Cabeçalho do modo byte, os dados, até 4 zeros de terminador, zeros até fechar o byte e os
// bytes de enchimento alternados 0xEC 0x11 até a capacidade da versão.
QByteArray dataCodewords(const QByteArray &data, int version)
{
    const qsizetype capacityBits = qsizetype(dataBytesOf(version)) * 8;
    BitBuffer bits;
    bits.append(ModeByte, ModeBits);
    bits.append(int(data.size()), countBits(version));
    for (const char byte : data)
        bits.append(static_cast<unsigned char>(byte), 8);
    bits.append(0, int(std::min<qsizetype>(4, capacityBits - bits.size())));
    bits.append(0, int((8 - bits.size() % 8) % 8));
    for (std::size_t pad = 0; bits.size() < capacityBits; ++pad)
        bits.append(PadBytes.at(pad % PadBytes.size()), 8);
    return bits.toBytes();
}

int gfMultiply(int x, int y)
{
    int product = 0;
    for (int bit = 7; bit >= 0; --bit) {
        product = (product << 1) ^ ((product >> 7) * GfPolynomial);
        product ^= ((y >> bit) & 1) * x;
    }
    return product;
}

// Coeficientes do polinômio gerador de grau `degree` (sem o termo de maior grau, que é 1).
std::vector<int> generator(int degree)
{
    std::vector<int> result(std::size_t(degree), 0);
    result.back() = 1;
    int root = 1;
    for (int step = 0; step < degree; ++step) {
        for (std::size_t index = 0; index < result.size(); ++index) {
            result[index] = gfMultiply(result[index], root);
            if (index + 1 < result.size())
                result[index] ^= result[index + 1];
        }
        root = gfMultiply(root, 0x02);
    }
    return result;
}

QList<QByteArray> splitBlocks(const QByteArray &codewords, const BlockLayout &layout)
{
    QList<QByteArray> blocks;
    qsizetype offset = 0;
    for (int block = 0; block < layout.shortBlocks + layout.longBlocks; ++block) {
        const int length = layout.shortDataBytes + (block < layout.shortBlocks ? 0 : 1);
        blocks.append(codewords.mid(offset, length));
        offset += length;
    }
    return blocks;
}

// Primeiro o i-ésimo byte de cada bloco, depois o seguinte...; blocos curtos acabam antes.
QByteArray interleave(const QList<QByteArray> &blocks)
{
    qsizetype longest = 0;
    for (const QByteArray &block : blocks)
        longest = std::max(longest, block.size());
    QByteArray result;
    for (qsizetype index = 0; index < longest; ++index) {
        for (const QByteArray &block : blocks) {
            if (index < block.size())
                result.append(block.at(index));
        }
    }
    return result;
}

} // namespace

int versionFor(qsizetype dataBytes)
{
    for (int version = MinVersion; version <= MaxVersion; ++version) {
        const qsizetype neededBits = ModeBits + countBits(version) + dataBytes * 8;
        if (neededBits <= qsizetype(dataBytesOf(version)) * 8)
            return version;
    }
    return 0;
}

QByteArray encode(const QByteArray &data, int version)
{
    if (version < MinVersion || version > MaxVersion || versionFor(data.size()) == 0
        || versionFor(data.size()) > version)
        return {};
    const BlockLayout &layout = layoutOf(version);
    const QList<QByteArray> blocks = splitBlocks(dataCodewords(data, version), layout);
    QList<QByteArray> corrections;
    for (const QByteArray &block : blocks)
        corrections.append(reedSolomon(block, layout.ecPerBlock));
    return interleave(blocks) + interleave(corrections);
}

QByteArray reedSolomon(const QByteArray &data, int ecBytes)
{
    const std::vector<int> divisor = generator(ecBytes);
    std::vector<int> remainder(divisor.size(), 0);
    for (const char byte : data) {
        const int factor = static_cast<unsigned char>(byte) ^ remainder.front();
        remainder.erase(remainder.begin());
        remainder.push_back(0);
        for (std::size_t index = 0; index < remainder.size(); ++index)
            remainder[index] ^= gfMultiply(divisor[index], factor);
    }
    QByteArray result;
    for (const int value : remainder)
        result.append(char(value));
    return result;
}

} // namespace fourclip::QrCodewords
