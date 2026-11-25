#include "AudioTimeline.h"

namespace fourclip {

AudioTimeline::AudioTimeline(int sampleRate, quint64 startNs, quint64 toleranceFrames)
    : m_sampleRate(quint64(sampleRate > 0 ? sampleRate : 0))
    , m_startNs(startNs)
    , m_toleranceFrames(toleranceFrames)
{
}

// Segundos inteiros e o resto separados: (agora − início) × taxa não cabe em 64 bits depois de
// algumas horas em nanossegundos.
quint64 AudioTimeline::expectedFrames(quint64 nowNs) const
{
    if (nowNs <= m_startNs)
        return 0;
    const quint64 elapsed = nowNs - m_startNs;
    const quint64 seconds = elapsed / NanosecondsPerSecond;
    const quint64 rest = elapsed % NanosecondsPerSecond;
    return seconds * m_sampleRate + rest * m_sampleRate / NanosecondsPerSecond;
}

quint64 AudioTimeline::missingFrames(quint64 nowNs, quint64 framesWritten) const
{
    const quint64 expected = expectedFrames(nowNs);
    return expected > framesWritten ? expected - framesWritten : 0;
}

quint64 AudioTimeline::silenceBefore(quint64 nowNs, quint64 framesWritten) const
{
    const quint64 missing = missingFrames(nowNs, framesWritten);
    return missing > m_toleranceFrames ? missing : 0;
}

} // namespace fourclip
