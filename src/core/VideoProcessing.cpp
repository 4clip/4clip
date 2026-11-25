#include "VideoProcessing.h"

#include <QMetaType>

#include <array>
#include <utility>

namespace fourclip {

namespace {

using Quality = VideoProcessing::ScaleQuality;

const std::array<std::pair<Quality, QLatin1String>, 3> QualityNames{{
    {Quality::Bicubic, QLatin1String("bicubic")},
    {Quality::Bilinear, QLatin1String("bilinear")},
    {Quality::Lanczos, QLatin1String("lanczos")},
}};

const QString ScaleQualityKey = QStringLiteral("scaleQuality");
const QString HardwareDecodingKey = QStringLiteral("hardwareDecoding");

} // namespace

QVariantMap VideoProcessing::toMap() const
{
    return {
        {ScaleQualityKey, scaleQualityName(scaleQuality)},
        {HardwareDecodingKey, hardwareDecoding},
    };
}

VideoProcessing VideoProcessing::fromMap(const QVariantMap &map)
{
    VideoProcessing processing;
    processing.scaleQuality = scaleQualityFromName(map.value(ScaleQualityKey).toString())
                                  .value_or(processing.scaleQuality);
    // Só um booleano de verdade: "false" em texto ou um número não viram outra coisa por engano.
    const QVariant hardware = map.value(HardwareDecodingKey);
    if (hardware.typeId() == QMetaType::Bool)
        processing.hardwareDecoding = hardware.toBool();
    return processing;
}

bool VideoProcessing::needsNewSource(InputKind::Value kind, const VideoProcessing &previous) const
{
    if (hardwareDecoding == previous.hardwareDecoding)
        return false;
    return kind == InputKind::Video || kind == InputKind::List || kind == InputKind::Stream;
}

QString VideoProcessing::scaleQualityName(ScaleQuality quality)
{
    for (const auto &[value, name] : QualityNames) {
        if (value == quality)
            return name;
    }
    return QualityNames.front().second;
}

std::optional<VideoProcessing::ScaleQuality> VideoProcessing::scaleQualityFromName(const QString &name)
{
    for (const auto &[value, known] : QualityNames) {
        if (name == known)
            return value;
    }
    return std::nullopt;
}

} // namespace fourclip
