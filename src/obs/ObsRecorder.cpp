#include "ObsRecorder.h"

#include "Logging.h"

#include <QCoreApplication>
#include <QStringList>

#include <utility>

namespace take {

namespace {

constexpr int VideoBitrateKbps = 12000; // 1080p30 com folga para câmeras em movimento
constexpr int AudioBitrateKbps = 160;

// MP4 fragmentado: o arquivo continua tocável mesmo se o computador travar no meio.
constexpr const char *FragmentedMp4 = "movflags=frag_keyframe+empty_moov+delay_moov";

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

bool ObsRecorder::start(const QString &filePath, QString *error)
{
    if (active())
        return true;
    if (!prepareEncoders(error))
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

    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "path", filePath.toUtf8().constData());
    obs_data_set_string(settings, "muxer_settings", FragmentedMp4);
    obs_output_update(m_output, settings);
    obs_output_set_video_encoder(m_output, m_video);
    obs_output_set_audio_encoder(m_output, m_audio, 0);

    if (!obs_output_start(m_output)) {
        const char *reason = obs_output_get_last_error(m_output);
        *error = tr("A gravação não iniciou: %1").arg(reason ? QString::fromUtf8(reason) : tr("motivo desconhecido"));
        return false;
    }
    qCInfo(lcOutput) << "Gravando em" << filePath;
    return true;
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

bool ObsRecorder::prepareEncoders(QString *error)
{
    if (!m_video) {
        // Encoder de hardware da Apple quando existe; x264 (CPU) como reserva.
        const QString id = firstEncoder({"com.apple.videotoolbox.videoencoder.ave.avc", "obs_x264"});
        OBSDataAutoRelease settings = obs_data_create();
        obs_data_set_int(settings, "bitrate", VideoBitrateKbps);
        obs_data_set_string(settings, "rate_control", "CBR");
        m_video = obs_video_encoder_create(id.toUtf8().constData(), "Take · vídeo", settings, nullptr);
        if (m_video)
            obs_encoder_set_video(m_video, obs_get_video());
    }
    if (!m_audio) {
        const QString id = firstEncoder({"CoreAudio_AAC", "ffmpeg_aac"});
        OBSDataAutoRelease settings = obs_data_create();
        obs_data_set_int(settings, "bitrate", AudioBitrateKbps);
        m_audio = obs_audio_encoder_create(id.toUtf8().constData(), "Take · áudio", settings, 0, nullptr);
        if (m_audio)
            obs_encoder_set_audio(m_audio, obs_get_audio());
    }
    if (!m_video || !m_audio) {
        *error = tr("Nenhum encoder de vídeo ou áudio disponível para gravar.");
        return false;
    }
    return true;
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
