#include "ImpactEstimate.h"

#include <algorithm>
#include <cmath>

namespace fourclip {

namespace {

constexpr double MsPerSecond = 1000.0;
constexpr double Percent = 100.0;
constexpr double SameSizeGap = 1e-9;

double clampPercent(double value)
{
    return std::clamp(value, 0.0, Percent);
}

double pixels(const VideoFormat &format)
{
    return double(format.width) * double(format.height);
}

// Mesma altura primeiro; depois o número de pixels mais próximo (em proporção: 1440p fica mais
// perto de 1080p que de 4K); empate, a taxa mais próxima.
bool isCloser(const FormatMeasurement &candidate, const FormatMeasurement &best, const VideoFormat &format)
{
    const bool sameHeight = candidate.format.height == format.height;
    if (sameHeight != (best.format.height == format.height))
        return sameHeight;
    const double candidateGap = std::abs(std::log(pixels(candidate.format) / pixels(format)));
    const double bestGap = std::abs(std::log(pixels(best.format) / pixels(format)));
    if (std::abs(candidateGap - bestGap) > SameSizeGap)
        return candidateGap < bestGap;
    return std::abs(candidate.format.fps - format.fps) < std::abs(best.format.fps - format.fps);
}

} // namespace

std::optional<ImpactEstimate> ImpactEstimate::estimate(const QList<FormatMeasurement> &samples,
                                                       const VideoFormat &format, const ProjectLoad &load)
{
    const FormatMeasurement *sample = closest(samples, format);
    if (!sample || format.fps <= 0)
        return std::nullopt;
    const double weight = projectWeight(load) * pixelScale(*sample, format);
    ImpactEstimate impact;
    impact.gpuPercent = clampPercent(sample->gpuCostMs() * format.fps / MsPerSecond * Percent * weight);
    impact.cpuPercent = clampPercent(sample->cpuPercent * format.fps / sample->format.fps * weight);
    impact.level = levelFor(impact.gpuPercent);
    return impact;
}

double ImpactEstimate::projectWeight(const ProjectLoad &load)
{
    const int extraInputs = std::max(0, load.inputs - TestSceneInputs);
    return 1.0 + InputWeight * extraInputs + CameraWeight * std::max(0, load.cameras)
           + DestinationWeight * std::max(0, load.streamDestinations) + IsoWeight * std::max(0, load.isoInputs);
}

ImpactEstimate::Level ImpactEstimate::levelFor(double gpuPercent)
{
    if (gpuPercent >= LimitFromPercent)
        return Level::Limit;
    if (gpuPercent >= ModerateFromPercent)
        return Level::Moderate;
    return Level::Comfortable;
}

QString ImpactEstimate::key(Level level)
{
    switch (level) {
    case Level::Comfortable: return QStringLiteral("comfortable");
    case Level::Moderate: return QStringLiteral("moderate");
    case Level::Limit: return QStringLiteral("limit");
    }
    return QStringLiteral("limit");
}

const FormatMeasurement *ImpactEstimate::closest(const QList<FormatMeasurement> &samples, const VideoFormat &format)
{
    const FormatMeasurement *best = nullptr;
    for (const FormatMeasurement &sample : samples) {
        if (sample.isValid() && (!best || isCloser(sample, *best, format)))
            best = &sample;
    }
    return best;
}

double ImpactEstimate::pixelScale(const FormatMeasurement &sample, const VideoFormat &format)
{
    return pixels(format) / pixels(sample.format);
}

} // namespace fourclip
