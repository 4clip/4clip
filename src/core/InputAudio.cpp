#include "InputAudio.h"

namespace take {

QVariantMap InputAudio::toMap() const
{
    return {
        {QStringLiteral("gainDb"), gainDb},
        {QStringLiteral("delayMs"), delayMs},
        {QStringLiteral("noiseGate"), noiseGate},
        {QStringLiteral("compressor"), compressor},
    };
}

InputAudio InputAudio::fromMap(const QVariantMap &map)
{
    InputAudio audio;
    audio.gainDb = map.value(QStringLiteral("gainDb"), audio.gainDb).toDouble();
    audio.delayMs = map.value(QStringLiteral("delayMs"), audio.delayMs).toInt();
    audio.noiseGate = map.value(QStringLiteral("noiseGate"), false).toBool();
    audio.compressor = map.value(QStringLiteral("compressor"), false).toBool();
    return audio;
}

} // namespace take
