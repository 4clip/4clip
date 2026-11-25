#include "InputAudio.h"

#include <algorithm>

namespace fourclip {

namespace {

const QString EqualizerKey = QStringLiteral("equalizer");
const QString EqLowKey = QStringLiteral("eqLowDb");
const QString EqMidKey = QStringLiteral("eqMidDb");
const QString EqHighKey = QStringLiteral("eqHighDb");

double eqBand(const QVariantMap &map, const QString &key)
{
    return std::clamp(map.value(key, 0.0).toDouble(), InputAudio::MinEqDb, InputAudio::MaxEqDb);
}

} // namespace

QVariantMap InputAudio::toMap() const
{
    return {
        {QStringLiteral("gainDb"), gainDb},
        {QStringLiteral("delayMs"), delayMs},
        {QStringLiteral("noiseGate"), noiseGate},
        {QStringLiteral("compressor"), compressor},
        {EqualizerKey, equalizer},
        {EqLowKey, eqLowDb},
        {EqMidKey, eqMidDb},
        {EqHighKey, eqHighDb},
    };
}

InputAudio InputAudio::fromMap(const QVariantMap &map)
{
    InputAudio audio;
    audio.gainDb = map.value(QStringLiteral("gainDb"), audio.gainDb).toDouble();
    audio.delayMs = map.value(QStringLiteral("delayMs"), audio.delayMs).toInt();
    audio.noiseGate = map.value(QStringLiteral("noiseGate"), false).toBool();
    audio.compressor = map.value(QStringLiteral("compressor"), false).toBool();
    audio.equalizer = map.value(EqualizerKey, false).toBool();
    audio.eqLowDb = eqBand(map, EqLowKey);
    audio.eqMidDb = eqBand(map, EqMidKey);
    audio.eqHighDb = eqBand(map, EqHighKey);
    return audio;
}

} // namespace fourclip
