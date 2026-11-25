#include "FormatMeasurement.h"

namespace fourclip {

namespace {

constexpr int UltraHdHeight = 2160;

const QString WidthKey = QStringLiteral("width");
const QString HeightKey = QStringLiteral("height");
const QString FpsKey = QStringLiteral("fps");
const QString FrameCostKey = QStringLiteral("frameCostMs");
const QString CpuKey = QStringLiteral("cpuPercent");
const QString FramesKey = QStringLiteral("frames");
const QString DroppedKey = QStringLiteral("droppedFrames");
const QString GpuKey = QStringLiteral("gpuMs");
const QString MeasuredFpsKey = QStringLiteral("measuredFps");
const QString EncodedKey = QStringLiteral("encoded");

} // namespace

QVariantMap FormatMeasurement::toMap() const
{
    return {
        {WidthKey, format.width},       {HeightKey, format.height}, {FpsKey, format.fps},
        {FrameCostKey, frameCostMs},    {CpuKey, cpuPercent},       {FramesKey, frames},
        {DroppedKey, droppedFrames},    {GpuKey, gpuMs},            {MeasuredFpsKey, measuredFps},
        {EncodedKey, encoded},
    };
}

FormatMeasurement FormatMeasurement::fromMap(const QVariantMap &map)
{
    FormatMeasurement sample;
    sample.format.width = map.value(WidthKey).toInt();
    sample.format.height = map.value(HeightKey).toInt();
    sample.format.fps = map.value(FpsKey).toDouble();
    if (!sample.isValid())
        sample.format = {0, 0, 0.0};
    sample.frameCostMs = qMax(0.0, map.value(FrameCostKey).toDouble());
    sample.cpuPercent = qMax(0.0, map.value(CpuKey).toDouble());
    sample.frames = qMax(0LL, map.value(FramesKey).toLongLong());
    sample.droppedFrames = qMax(0LL, map.value(DroppedKey).toLongLong());
    sample.gpuMs = map.contains(GpuKey) ? map.value(GpuKey).toDouble() : -1.0;
    sample.measuredFps = qMax(0.0, map.value(MeasuredFpsKey).toDouble());
    sample.encoded = map.value(EncodedKey, true).toBool();
    return sample;
}

QString FormatMeasurement::formatName(const VideoFormat &format)
{
    if (format.height == UltraHdHeight)
        return QStringLiteral("4K %1").arg(format.fps);
    return format.label();
}

} // namespace fourclip
