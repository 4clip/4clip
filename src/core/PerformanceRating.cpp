#include "PerformanceRating.h"

#include <algorithm>

namespace fourclip::PerformanceRating {

namespace {

constexpr double MsPerSecond = 1000.0;
constexpr double Percent = 100.0;

Headroom byLoad(double load)
{
    if (load < PlentyBelowPercent)
        return Headroom::Plenty;
    if (load < ComfortableBelowPercent)
        return Headroom::Comfortable;
    if (load < TightBelowPercent)
        return Headroom::Tight;
    return Headroom::NotRecommended;
}

Headroom byDrops(const FormatMeasurement &sample)
{
    if (sample.frames <= 0 || sample.droppedFrames < MinDroppedFrames)
        return Headroom::Plenty;
    const double ratio = double(sample.droppedFrames) / double(sample.frames);
    if (ratio > NotRecommendedDropRatio)
        return Headroom::NotRecommended;
    if (ratio > TightDropRatio)
        return Headroom::Tight;
    return Headroom::Plenty;
}

} // namespace

double loadPercent(const FormatMeasurement &sample)
{
    if (sample.format.fps <= 0)
        return 0.0;
    const double frameBudgetMs = MsPerSecond / sample.format.fps;
    return sample.frameCostMs / frameBudgetMs * Percent;
}

Headroom rate(const FormatMeasurement &sample)
{
    return std::max(byLoad(loadPercent(sample)), byDrops(sample));
}

QString key(Headroom headroom)
{
    switch (headroom) {
    case Headroom::Plenty: return QStringLiteral("plenty");
    case Headroom::Comfortable: return QStringLiteral("comfortable");
    case Headroom::Tight: return QStringLiteral("tight");
    case Headroom::NotRecommended: return QStringLiteral("notRecommended");
    }
    return QStringLiteral("notRecommended");
}

} // namespace fourclip::PerformanceRating
