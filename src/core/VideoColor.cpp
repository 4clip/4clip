#include "VideoColor.h"

#include <array>
#include <utility>

namespace fourclip {

namespace {

using Space = VideoColor::Space;
using Range = VideoColor::Range;

const std::array<std::pair<Space, QLatin1String>, 2> SpaceNames{{
    {Space::Rec709, QLatin1String("rec709")},
    {Space::Rec601, QLatin1String("rec601")},
}};

const std::array<std::pair<Range, QLatin1String>, 2> RangeNames{{
    {Range::Limited, QLatin1String("limited")},
    {Range::Full, QLatin1String("full")},
}};

const QString SpaceKey = QStringLiteral("colorSpace");
const QString RangeKey = QStringLiteral("colorRange");

template<typename Value, std::size_t Count>
QString nameOf(const std::array<std::pair<Value, QLatin1String>, Count> &names, Value value)
{
    for (const auto &[known, name] : names) {
        if (known == value)
            return name;
    }
    return names.front().second;
}

template<typename Value, std::size_t Count>
std::optional<Value> valueOf(const std::array<std::pair<Value, QLatin1String>, Count> &names, const QString &name)
{
    for (const auto &[value, known] : names) {
        if (name == known)
            return value;
    }
    return std::nullopt;
}

} // namespace

QVariantMap VideoColor::toMap() const
{
    return {{SpaceKey, spaceName(space)}, {RangeKey, rangeName(range)}};
}

VideoColor VideoColor::fromMap(const QVariantMap &map)
{
    VideoColor color;
    color.space = spaceFromName(map.value(SpaceKey).toString()).value_or(color.space);
    color.range = rangeFromName(map.value(RangeKey).toString()).value_or(color.range);
    return color;
}

QString VideoColor::spaceName(Space space)
{
    return nameOf(SpaceNames, space);
}

std::optional<VideoColor::Space> VideoColor::spaceFromName(const QString &name)
{
    return valueOf(SpaceNames, name);
}

QString VideoColor::rangeName(Range range)
{
    return nameOf(RangeNames, range);
}

std::optional<VideoColor::Range> VideoColor::rangeFromName(const QString &name)
{
    return valueOf(RangeNames, name);
}

} // namespace fourclip
