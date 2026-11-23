// Só entra no build com -DTAKE_NDI_SDK_DIR apontando para o SDK do NDI: confere, em tempo de
// compilação, que as declarações próprias do NdiAbi.h batem com os headers oficiais. Não gera
// código e não vai para o app. Sem o SDK (o normal), este arquivo nem é compilado.

#include "NdiAbi.h"

#include <Processing.NDI.Lib.h>

#include <cstddef>

namespace take::ndi {
namespace {

#define TAKE_NDI_SAME_FIELD(ours, field, theirs, theirField)                                                          \
    static_assert(offsetof(ours, field) == offsetof(theirs, theirField), #ours "::" #field)

static_assert(sizeof(Source) == sizeof(NDIlib_source_t));
TAKE_NDI_SAME_FIELD(Source, name, NDIlib_source_t, p_ndi_name);
TAKE_NDI_SAME_FIELD(Source, urlAddress, NDIlib_source_t, p_url_address);

static_assert(sizeof(SendCreate) == sizeof(NDIlib_send_create_t));
TAKE_NDI_SAME_FIELD(SendCreate, groups, NDIlib_send_create_t, p_groups);
TAKE_NDI_SAME_FIELD(SendCreate, clockVideo, NDIlib_send_create_t, clock_video);
TAKE_NDI_SAME_FIELD(SendCreate, clockAudio, NDIlib_send_create_t, clock_audio);

static_assert(sizeof(FindCreate) == sizeof(NDIlib_find_create_t));
TAKE_NDI_SAME_FIELD(FindCreate, groups, NDIlib_find_create_t, p_groups);
TAKE_NDI_SAME_FIELD(FindCreate, extraIps, NDIlib_find_create_t, p_extra_ips);

static_assert(sizeof(RecvCreateV3) == sizeof(NDIlib_recv_create_v3_t));
TAKE_NDI_SAME_FIELD(RecvCreateV3, color, NDIlib_recv_create_v3_t, color_format);
TAKE_NDI_SAME_FIELD(RecvCreateV3, bandwidth, NDIlib_recv_create_v3_t, bandwidth);
TAKE_NDI_SAME_FIELD(RecvCreateV3, allowVideoFields, NDIlib_recv_create_v3_t, allow_video_fields);
TAKE_NDI_SAME_FIELD(RecvCreateV3, recvName, NDIlib_recv_create_v3_t, p_ndi_recv_name);

static_assert(sizeof(Tally) == sizeof(NDIlib_tally_t));

static_assert(sizeof(VideoFrameV2) == sizeof(NDIlib_video_frame_v2_t));
TAKE_NDI_SAME_FIELD(VideoFrameV2, fourCc, NDIlib_video_frame_v2_t, FourCC);
TAKE_NDI_SAME_FIELD(VideoFrameV2, frameRateN, NDIlib_video_frame_v2_t, frame_rate_N);
TAKE_NDI_SAME_FIELD(VideoFrameV2, pictureAspectRatio, NDIlib_video_frame_v2_t, picture_aspect_ratio);
TAKE_NDI_SAME_FIELD(VideoFrameV2, frameFormat, NDIlib_video_frame_v2_t, frame_format_type);
TAKE_NDI_SAME_FIELD(VideoFrameV2, timecode, NDIlib_video_frame_v2_t, timecode);
TAKE_NDI_SAME_FIELD(VideoFrameV2, data, NDIlib_video_frame_v2_t, p_data);
TAKE_NDI_SAME_FIELD(VideoFrameV2, lineStrideBytes, NDIlib_video_frame_v2_t, line_stride_in_bytes);
TAKE_NDI_SAME_FIELD(VideoFrameV2, metadata, NDIlib_video_frame_v2_t, p_metadata);
TAKE_NDI_SAME_FIELD(VideoFrameV2, timestamp, NDIlib_video_frame_v2_t, timestamp);

static_assert(sizeof(AudioFrameV3) == sizeof(NDIlib_audio_frame_v3_t));
TAKE_NDI_SAME_FIELD(AudioFrameV3, samples, NDIlib_audio_frame_v3_t, no_samples);
TAKE_NDI_SAME_FIELD(AudioFrameV3, timecode, NDIlib_audio_frame_v3_t, timecode);
TAKE_NDI_SAME_FIELD(AudioFrameV3, fourCc, NDIlib_audio_frame_v3_t, FourCC);
TAKE_NDI_SAME_FIELD(AudioFrameV3, data, NDIlib_audio_frame_v3_t, p_data);
TAKE_NDI_SAME_FIELD(AudioFrameV3, channelStrideBytes, NDIlib_audio_frame_v3_t, channel_stride_in_bytes);
TAKE_NDI_SAME_FIELD(AudioFrameV3, timestamp, NDIlib_audio_frame_v3_t, timestamp);

static_assert(sizeof(MetadataFrame) == sizeof(NDIlib_metadata_frame_t));
TAKE_NDI_SAME_FIELD(MetadataFrame, data, NDIlib_metadata_frame_t, p_data);

#undef TAKE_NDI_SAME_FIELD

static_assert(FourCcUyvy == int(NDIlib_FourCC_video_type_UYVY));
static_assert(FourCcBgra == int(NDIlib_FourCC_video_type_BGRA));
static_assert(FourCcBgrx == int(NDIlib_FourCC_video_type_BGRX));
static_assert(FourCcFltp == int(NDIlib_FourCC_audio_type_FLTP));
static_assert(FrameInterleaved == int(NDIlib_frame_format_type_interleaved));
static_assert(FrameProgressive == int(NDIlib_frame_format_type_progressive));
static_assert(FrameNone == int(NDIlib_frame_type_none) && FrameVideo == int(NDIlib_frame_type_video)
              && FrameAudio == int(NDIlib_frame_type_audio) && FrameMetadata == int(NDIlib_frame_type_metadata)
              && FrameError == int(NDIlib_frame_type_error)
              && FrameStatusChange == int(NDIlib_frame_type_status_change));
static_assert(ColorBgrxBgra == int(NDIlib_recv_color_format_BGRX_BGRA));
static_assert(ColorUyvyBgra == int(NDIlib_recv_color_format_UYVY_BGRA));
static_assert(BandwidthLowest == int(NDIlib_recv_bandwidth_lowest));
static_assert(BandwidthHighest == int(NDIlib_recv_bandwidth_highest));

} // namespace
} // namespace take::ndi
