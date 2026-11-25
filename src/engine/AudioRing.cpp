#include "AudioRing.h"

#include <algorithm>

namespace fourclip {

AudioRing::AudioRing(int capacityFrames)
    : m_samples(std::size_t(std::max(capacityFrames, 1)) * Channels, 0.0f)
    , m_capacity(quint64(std::max(capacityFrames, 1)))
{
}

int AudioRing::write(const float *left, const float *right, int frames)
{
    if (!left || frames <= 0)
        return 0;
    const quint64 written = m_written.load(std::memory_order_relaxed);
    const quint64 read = m_read.load(std::memory_order_acquire);
    const quint64 space = m_capacity - (written - read);
    const int fitting = int(std::min<quint64>(space, quint64(frames)));
    const float *second = right ? right : left;
    for (int frame = 0; frame < fitting; ++frame) {
        const std::size_t at = std::size_t((written + quint64(frame)) % m_capacity) * Channels;
        m_samples[at] = left[frame];
        m_samples[at + 1] = second[frame];
    }
    m_written.store(written + quint64(fitting), std::memory_order_release);
    if (fitting < frames)
        m_dropped.fetch_add(quint64(frames - fitting), std::memory_order_relaxed);
    return fitting;
}

int AudioRing::read(float *interleaved, int frames)
{
    if (!interleaved || frames <= 0)
        return 0;
    const quint64 read = m_read.load(std::memory_order_relaxed);
    const quint64 written = m_written.load(std::memory_order_acquire);
    const int count = int(std::min<quint64>(written - read, quint64(frames)));
    for (int frame = 0; frame < count; ++frame) {
        const std::size_t at = std::size_t((read + quint64(frame)) % m_capacity) * Channels;
        interleaved[frame * Channels] = m_samples[at];
        interleaved[frame * Channels + 1] = m_samples[at + 1];
    }
    m_read.store(read + quint64(count), std::memory_order_release);
    return count;
}

const float *AudioRing::peek(int offset) const
{
    const quint64 read = m_read.load(std::memory_order_relaxed);
    return &m_samples[std::size_t((read + quint64(offset)) % m_capacity) * Channels];
}

void AudioRing::skip(int frames)
{
    const int count = std::clamp(frames, 0, available());
    m_read.store(m_read.load(std::memory_order_relaxed) + quint64(count), std::memory_order_release);
}

void AudioRing::discard()
{
    m_read.store(m_written.load(std::memory_order_acquire), std::memory_order_release);
}

int AudioRing::available() const
{
    return int(m_written.load(std::memory_order_acquire) - m_read.load(std::memory_order_acquire));
}

} // namespace fourclip
