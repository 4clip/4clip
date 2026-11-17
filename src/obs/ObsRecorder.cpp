#include "ObsRecorder.h"

#include "Logging.h"

#include <QCoreApplication>
#include <QStringList>

#include <utility>

namespace take {

namespace {

// MP4/MOV fragmentado: o arquivo continua tocável mesmo se o computador travar no meio.
constexpr const char *Fragmented = "movflags=frag_keyframe+empty_moov+delay_moov";
// ProRes 422 Proxy ('apco') no encoder ProRes da VideoToolbox.
constexpr long long ProResProxy = 0x6170636F;

// Nosso padrão de nome para o formato da libobs nas partes seguintes da gravação dividida.
QString obsFormat(QString pattern)
{
    pattern.replace(QLatin1String("%"), QLatin1String("%%"));
    pattern.replace(QLatin1String("{data}"), QLatin1String("%CCYY-%MM-%DD"));
    pattern.replace(QLatin1String("{hora}"), QLatin1String("%hh-%mm-%ss"));
    return pattern;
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

QString tr(const char *text)
{
    return QCoreApplication::translate("ObsRecorder", text);
}

} // namespace

ObsRecorder::ObsRecorder(StateCallback onState)
    : m_onState(std::move(onState))
{
}

ObsRecorder::~ObsRecorder()
{
    if (!m_output)
        return;
    signal_handler_t *handler = obs_output_get_signal_handler(m_output);
    signal_handler_disconnect(handler, "start", onStarted, this);
    signal_handler_disconnect(handler, "stop", onStopped, this);
    if (active())
        obs_output_force_stop(m_output);
}

bool ObsRecorder::start(const RecordingTarget &target, QString *error)
{
    if (active())
        return true;
    if (!prepareEncoders(target, error))
        return false;

    if (!m_output) {
        m_output = obs_output_create("ffmpeg_muxer", "Take · gravação", nullptr, nullptr);
        if (!m_output) {
            *error = tr("A saída de gravação (ffmpeg_muxer) não está disponível.");
            return false;
        }
        signal_handler_t *handler = obs_output_get_signal_handler(m_output);
        signal_handler_connect(handler, "start", onStarted, this);
        signal_handler_connect(handler, "stop", onStopped, this);
    }

    configureMuxer(target);
    obs_output_set_video_encoder(m_output, m_video);
    obs_output_set_audio_encoder(m_output, m_audio, 0);

    if (!obs_output_start(m_output)) {
        const char *reason = obs_output_get_last_error(m_output);
        *error = tr("A gravação não iniciou: %1").arg(reason ? QString::fromUtf8(reason) : tr("motivo desconhecido"));
        return false;
    }
    qCInfo(lcOutput) << "Gravando em" << target.path;
    return true;
}

void ObsRecorder::configureMuxer(const RecordingTarget &target)
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "path", target.path.toUtf8().constData());
    obs_data_set_string(settings, "muxer_settings", Fragmented);
    const bool split = target.splitSeconds > 0 || target.splitMegabytes > 0;
    obs_data_set_bool(settings, "split_file", split);
    obs_data_set_int(settings, "max_time_sec", target.splitSeconds);
    obs_data_set_int(settings, "max_size_mb", target.splitMegabytes);
    // Nome das partes seguintes, gerado pela libobs com a hora de cada parte.
    obs_data_set_string(settings, "directory", target.folder.toUtf8().constData());
    obs_data_set_string(settings, "format", obsFormat(target.namePattern).toUtf8().constData());
    obs_data_set_string(settings, "extension", target.extension.toUtf8().constData());
    obs_data_set_bool(settings, "allow_spaces", true);
    obs_data_set_bool(settings, "allow_overwrite", false);
    obs_output_update(m_output, settings);
}

void ObsRecorder::stop()
{
    if (active())
        obs_output_stop(m_output);
}

bool ObsRecorder::active() const
{
    return m_output && obs_output_active(m_output);
}

void ObsRecorder::onStarted(void *data, calldata_t *)
{
    auto *recorder = static_cast<ObsRecorder *>(data);
    recorder->m_onState(true, {});
}

void ObsRecorder::onStopped(void *data, calldata_t *params)
{
    auto *recorder = static_cast<ObsRecorder *>(data);
    const long long code = calldata_int(params, "code");
    const QString error = code == OBS_OUTPUT_SUCCESS ? QString() : tr("A gravação parou com erro (código %1).").arg(code);
    recorder->m_onState(false, error);
}

bool ObsRecorder::prepareEncoders(const RecordingTarget &target, QString *error)
{
    if (m_video && (m_codec != target.codec || m_videoKbps != target.videoKbps))
        m_video = nullptr;
    if (!m_video) {
        const QString id = encoderFor(target.codec);
        OBSDataAutoRelease settings = obs_data_create();
        if (target.codec == RecordingTarget::Codec::ProRes) {
            obs_data_set_int(settings, "codec_type", ProResProxy);
        } else {
            obs_data_set_int(settings, "bitrate", target.videoKbps);
            obs_data_set_string(settings, "rate_control", "CBR");
        }
        m_codec = target.codec;
        m_videoKbps = target.videoKbps;
        m_video = obs_video_encoder_create(id.toUtf8().constData(), "Take · vídeo", settings, nullptr);
        if (m_video)
            obs_encoder_set_video(m_video, obs_get_video());
    }
    if (!m_audio) {
        const QString id = firstEncoder({"CoreAudio_AAC", "ffmpeg_aac"});
        OBSDataAutoRelease settings = obs_data_create();
        obs_data_set_int(settings, "bitrate", target.audioKbps);
        m_audio = obs_audio_encoder_create(id.toUtf8().constData(), "Take · áudio", settings, 0, nullptr);
        if (m_audio)
            obs_encoder_set_audio(m_audio, obs_get_audio());
    }
    if (!m_video || !m_audio) {
        *error = tr("Nenhum encoder de vídeo ou áudio disponível para gravar neste formato.");
        return false;
    }
    return true;
}

// Encoder do codec pedido, de preferência o de hardware da Apple (VideoToolbox).
QString ObsRecorder::encoderFor(RecordingTarget::Codec codec)
{
    QString fallback;
    const char *id = nullptr;
    for (size_t index = 0; obs_enum_encoder_types(index, &id); ++index) {
        const char *encoderCodec = obs_get_encoder_codec(id);
        if (obs_get_encoder_type(id) != OBS_ENCODER_VIDEO || !encoderCodec
            || qstrcmp(encoderCodec, codecName(codec)) != 0)
            continue;
        const QString candidate = QString::fromUtf8(id);
        if (candidate.contains(QLatin1String("videotoolbox")))
            return candidate;
        if (fallback.isEmpty())
            fallback = candidate;
    }
    return fallback;
}

QString ObsRecorder::firstEncoder(std::initializer_list<const char *> candidates)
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

} // namespace take
