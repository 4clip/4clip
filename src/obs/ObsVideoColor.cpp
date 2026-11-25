#include "ObsVideoColor.h"

namespace fourclip {
namespace ObsVideoColor {

video_colorspace colorspace(VideoColor::Space space)
{
    switch (space) {
    case VideoColor::Space::Rec709: return VIDEO_CS_709;
    case VideoColor::Space::Rec601: return VIDEO_CS_601;
    }
    return VIDEO_CS_709;
}

video_range_type range(VideoColor::Range range)
{
    switch (range) {
    case VideoColor::Range::Limited: return VIDEO_RANGE_PARTIAL;
    case VideoColor::Range::Full: return VIDEO_RANGE_FULL;
    }
    return VIDEO_RANGE_PARTIAL;
}

} // namespace ObsVideoColor
} // namespace fourclip
