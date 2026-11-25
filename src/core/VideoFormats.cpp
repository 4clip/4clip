#include "VideoFormats.h"

#include <algorithm>
#include <cmath>

namespace fourclip::VideoFormats {

namespace {

constexpr double FpsTolerance = 0.001;

} // namespace

QList<Resolution> resolutions()
{
    return {{1280, 720}, {1920, 1080}, {3840, 2160}};
}

QList<double> frameRates()
{
    return {24.0, 25.0, 29.97, 30.0, 50.0, 59.94, 60.0};
}

bool isResolution(int width, int height)
{
    const QList<Resolution> all = resolutions();
    return std::any_of(all.cbegin(), all.cend(),
                       [&](const Resolution &r) { return r.width == width && r.height == height; });
}

bool isFrameRate(double fps)
{
    const QList<double> all = frameRates();
    return std::any_of(all.cbegin(), all.cend(), [&](double rate) { return std::abs(rate - fps) < FpsTolerance; });
}

bool same(const VideoFormat &a, const VideoFormat &b)
{
    return sameFrame(a, b) && a.color == b.color;
}

bool sameFrame(const VideoFormat &a, const VideoFormat &b)
{
    return a.width == b.width && a.height == b.height && std::abs(a.fps - b.fps) < FpsTolerance;
}

} // namespace fourclip::VideoFormats
