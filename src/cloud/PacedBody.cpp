#include "PacedBody.h"

#include "BandwidthLimiter.h"
#include "CloudClock.h"

#include <algorithm>
#include <cstring>
#include <utility>

namespace fourclip {

PacedBody::PacedBody(QByteArray data, BandwidthLimiter *limiter, CloudClock *clock, QObject *parent)
    : QIODevice(parent)
    , m_data(std::move(data))
    , m_limiter(limiter)
    , m_clock(clock)
{
    open(QIODevice::ReadOnly | QIODevice::Unbuffered);
}

// O fim é o fim do corpo, não "nada liberado agora" (o padrão do QIODevice olha
// bytesAvailable(), e o Qt tomaria a espera do limite por um corpo que acabou antes da hora).
bool PacedBody::atEnd() const
{
    return pos() >= m_data.size();
}

qint64 PacedBody::readData(char *data, qint64 maxSize)
{
    const qint64 position = pos();
    if (position >= m_data.size())
        return 0;
    if (m_released <= position)
        releaseNextBlock();
    const qint64 count = std::min(maxSize, m_released - position);
    if (count <= 0)
        return 0; // esperando o limite: o readyRead avisa quando liberar
    std::memcpy(data, m_data.constData() + position, static_cast<size_t>(count));
    return count;
}

void PacedBody::releaseNextBlock()
{
    if (m_waiting)
        return;
    const qint64 remaining = m_data.size() - m_released;
    const qint64 block = m_limiter->bytesPerSecond() > 0 ? std::min(BlockBytes, remaining) : remaining;
    const qint64 waitMs = m_limiter->reserve(block);
    if (waitMs <= 0) {
        m_released += block;
        return;
    }
    m_waiting = true;
    m_clock->schedule(waitMs, this, [this, block] {
        m_waiting = false;
        m_released += block;
        emit readyRead();
    });
}

} // namespace fourclip
