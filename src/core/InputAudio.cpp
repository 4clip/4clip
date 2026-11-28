#include "InputAudio.h"

#include <algorithm>

namespace fourclip {

namespace {

const QString EqualizerKey = QStringLiteral("equalizer");
const QString VolumeKey = QStringLiteral("volumeDb");
const QString ModeKey = QStringLiteral("audioMode");
const QString AlwaysOnValue = QStringLiteral("alwaysOn");
const QString FollowVideoValue = QStringLiteral("followVideo");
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
        {VolumeKey, volumeDb},
        {ModeKey, mode == Mode::AlwaysOn ? AlwaysOnValue : FollowVideoValue},
        {QStringLiteral("delayMs"), delayMs},
        {QStringLiteral("noiseGate"), noiseGate},
        {QStringLiteral("compressor"), compressor},
        {EqualizerKey, equalizer},
        {EqLowKey, eqLowDb},
        {EqMidKey, eqMidDb},
        {EqHighKey, eqHighDb},
    };
}

InputAudio::Mode InputAudio::defaultModeFor(InputKind::Value kind)
{
    return kind == InputKind::Video || kind == InputKind::List ? Mode::AlwaysOn : Mode::FollowVideo;
}

InputAudio InputAudio::fromMap(const QVariantMap &map, Mode missingMode)
{
    InputAudio audio;
    audio.gainDb = map.value(QStringLiteral("gainDb"), audio.gainDb).toDouble();
    audio.volumeDb = std::clamp(map.value(VolumeKey, 0.0).toDouble(), AudioVolume::MinDb, AudioVolume::MaxDb);
    if (!map.contains(ModeKey))
        audio.mode = missingMode;
    else
        audio.mode = map.value(ModeKey).toString() == AlwaysOnValue ? Mode::AlwaysOn : Mode::FollowVideo;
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
