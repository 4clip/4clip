#include "MasterBusFeed.h"

#include <algorithm>

namespace fourclip {

namespace {

constexpr std::uint64_t NanosecondsPerSecond = 1000000000ULL;

void copyOrSilence(const float *from, std::array<float, MasterBusFeed::BlockFrames> &to)
{
    if (from)
        std::copy_n(from, MasterBusFeed::BlockFrames, to.begin());
    else
        to.fill(0.0f);
}

} // namespace

MasterBusFeed::MasterBusFeed(int sampleRate)
    : m_blocks(std::size_t(Capacity))
    , m_blockNs(std::uint64_t(BlockFrames) * NanosecondsPerSecond / std::uint64_t(std::max(1, sampleRate)))
{
}

bool MasterBusFeed::push(std::uint64_t timestampNs, const float *left, const float *right, int frames)
{
    const std::uint64_t written = m_written.load(std::memory_order_relaxed);
    const std::uint64_t read = m_read.load(std::memory_order_acquire);
    if (frames != BlockFrames || written - read >= std::uint64_t(Capacity)) {
        m_dropped.fetch_add(1, std::memory_order_relaxed);
        return false;
    }
    Block &block = m_blocks[std::size_t(written % std::uint64_t(Capacity))];
    block.timestamp = timestampNs;
    copyOrSilence(left, block.left);
    copyOrSilence(right, block.right);
    m_written.store(written + 1, std::memory_order_release);
    return true;
}

bool MasterBusFeed::pull(std::uint64_t *timestampNs, float *left, float *right)
{
    const std::uint64_t written = m_written.load(std::memory_order_acquire);
    std::uint64_t read = m_read.load(std::memory_order_relaxed);
    if (!m_started) {
        if (written - read < std::uint64_t(PrefillBlocks))
            return false;
        m_started = true;
    }
    repayDebt(read, written);
    if (written == read) {
        m_read.store(read, std::memory_order_release);
        silence(timestampNs, left, right);
        return true;
    }
    const Block &block = m_blocks[std::size_t(read % std::uint64_t(Capacity))];
    std::copy(block.left.begin(), block.left.end(), left);
    std::copy(block.right.begin(), block.right.end(), right);
    // Com dívida, o bloco sai atrasado: o timestamp segue a saída (sem voltar no tempo).
    m_lastTimestamp = m_debt > 0 ? m_lastTimestamp + m_blockNs : block.timestamp;
    *timestampNs = m_lastTimestamp;
    m_read.store(read + 1, std::memory_order_release);
    return true;
}

// Blocos que chegaram atrasados: no lugar deles já saiu silêncio. Só os que sobram além da folga
// (PrefillBlocks) são descartados. Descartar o único bloco da fila deixava a saída vazia de novo:
// com a libobs um pouco atrás do audio_t (fase das threads, comum no Windows), cada bloco chegava
// "atrasado", era descartado, e o Master ficava em silêncio para sempre.
void MasterBusFeed::repayDebt(std::uint64_t &read, std::uint64_t written)
{
    while (m_debt > 0 && written - read > std::uint64_t(PrefillBlocks)) {
        ++read;
        --m_debt;
    }
}

void MasterBusFeed::silence(std::uint64_t *timestampNs, float *left, float *right)
{
    std::fill_n(left, BlockFrames, 0.0f);
    std::fill_n(right, BlockFrames, 0.0f);
    m_lastTimestamp += m_blockNs;
    *timestampNs = m_lastTimestamp;
    ++m_debt;
    m_underruns.fetch_add(1, std::memory_order_relaxed);
}

} // namespace fourclip
