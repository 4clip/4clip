#include "ObsEncoders.h"

#include "ObsPlatformNames.h"

#include <QStringList>

#include <algorithm>

namespace fourclip::ObsEncoders {

namespace {

// ProRes 422 Proxy ('apco') no encoder ProRes da VideoToolbox.
constexpr long long ProResProxy = 0x6170636F;
// Formato em que encoding.videoKbps do ProRes vale (1080p30).
constexpr double ReferencePixelsPerSecond = 1920.0 * 1080.0 * 30.0;

// Encoder de hardware do sistema (VideoToolbox no macOS; NVENC, Quick Sync ou AMF no Windows).
bool isHardware(const QString &id)
{
    return std::any_of(ObsPlatformNames::HardwareMarks.cbegin(), ObsPlatformNames::HardwareMarks.cend(),
                       [&id](const char *mark) { return id.contains(QLatin1String(mark)); });
}

const char *codecName(RecordingTarget::Codec codec)
{
    switch (codec) {
    case RecordingTarget::Codec::H264: return "h264";
    case RecordingTarget::Codec::Hevc: return "hevc";
    case RecordingTarget::Codec::ProRes: return "prores";
    }
    return "h264";
}

} // namespace

QString videoEncoderId(RecordingTarget::Codec codec)
{
    QString fallback;
    const char *id = nullptr;
    for (size_t index = 0; obs_enum_encoder_types(index, &id); ++index) {
        const char *encoderCodec = obs_get_encoder_codec(id);
        if (obs_get_encoder_type(id) != OBS_ENCODER_VIDEO || !encoderCodec
            || qstrcmp(encoderCodec, codecName(codec)) != 0)
            continue;
        const QString candidate = QString::fromUtf8(id);
        if (isHardware(candidate))
            return candidate;
        if (fallback.isEmpty())
            fallback = candidate;
    }
    return fallback;
}

QString firstAvailable(std::initializer_list<const char *> candidates)
{
    QStringList available;
    const char *id = nullptr;
    for (size_t index = 0; obs_enum_encoder_types(index, &id); ++index)
        available.append(QString::fromUtf8(id));

    for (const char *candidate : candidates) {
        if (available.contains(QString::fromLatin1(candidate)))
            return QString::fromLatin1(candidate);
    }
    return {};
}

OBSEncoderAutoRelease createVideo(const OutputEncoding &encoding, const char *name, video_t *video)
{
    const QString id = videoEncoderId(encoding.codec);
    if (id.isEmpty())
        return nullptr;
    OBSDataAutoRelease settings = obs_data_create();
    if (encoding.codec == RecordingTarget::Codec::ProRes) {
        obs_data_set_int(settings, "codec_type", ProResProxy);
    } else {
        obs_data_set_int(settings, "bitrate", encoding.videoKbps);
        obs_data_set_string(settings, "rate_control", "CBR");
    }
    OBSEncoderAutoRelease encoder = obs_video_encoder_create(id.toUtf8().constData(), name, settings, nullptr);
    if (encoder)
        obs_encoder_set_video(encoder, video);
    return encoder;
}

audio_t *mixAudio(int mix, audio_t *masterAudio)
{
    return mix == AudioMixes::Master && masterAudio ? masterAudio : obs_get_audio();
}

OBSEncoderAutoRelease createAudio(int kbps, int mix, const char *name, audio_t *masterAudio)
{
    const int mixer = AudioMixes::isValid(mix) ? mix : AudioMixes::Master;
    const QString id = firstAvailable({"CoreAudio_AAC", "ffmpeg_aac"});
    if (id.isEmpty())
        return nullptr;
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_int(settings, "bitrate", kbps);
    OBSEncoderAutoRelease encoder = obs_audio_encoder_create(id.toUtf8().constData(), name, settings,
                                                                     size_t(mixer), nullptr);
    if (encoder) // no audio_t do Master do 4clip, a soma está na mixagem 0, como na libobs
        obs_encoder_set_audio(encoder, mixAudio(mixer, masterAudio));
    return encoder;
}

int expectedVideoKbps(const OutputEncoding &encoding)
{
    obs_video_info ovi{};
    if (encoding.codec != RecordingTarget::Codec::ProRes || !obs_get_video_info(&ovi) || ovi.fps_den == 0)
        return encoding.videoKbps;
    const double fps = double(ovi.fps_num) / double(ovi.fps_den);
    const double scale = double(ovi.output_width) * double(ovi.output_height) * fps / ReferencePixelsPerSecond;
    return qRound(encoding.videoKbps * std::max(1.0, scale));
}

} // namespace fourclip::ObsEncoders
