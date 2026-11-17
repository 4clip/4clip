#include "ObsStreamer.h"

#include "Logging.h"

#include <QCoreApplication>
#include <QStringList>

#include <utility>

namespace take {

namespace {

constexpr int ReconnectRetries = 120; // 120 × 5 s = 10 minutos tentando
constexpr int ReconnectDelaySeconds = 5;
constexpr int KeyframeSeconds = 2; // exigido por YouTube e Facebook

QString tr(const char *text)
{
    return QCoreApplication::translate("ObsStreamer", text);
}

QString firstEncoder(std::initializer_list<const char *> candidates)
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

OBSEncoderAutoRelease videoEncoder(const StreamTarget &target)
{
    const QString id = target.hardwareEncoder
                           ? firstEncoder({"com.apple.videotoolbox.videoencoder.ave.avc", "obs_x264"})
                           : firstEncoder({"obs_x264", "com.apple.videotoolbox.videoencoder.ave.avc"});
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_int(settings, "bitrate", target.videoKbps);
    obs_data_set_string(settings, "rate_control", "CBR");
    obs_data_set_int(settings, "keyint_sec", KeyframeSeconds);
    OBSEncoderAutoRelease encoder = obs_video_encoder_create(id.toUtf8().constData(), "Take · transmissão (vídeo)",
                                                            settings, nullptr);
    if (encoder) {
        obs_encoder_set_scaled_size(encoder, uint32_t(target.width), uint32_t(target.height));
        obs_encoder_set_video(encoder, obs_get_video());
    }
    return encoder;
}

OBSEncoderAutoRelease audioEncoder(const StreamTarget &target)
{
    const QString id = firstEncoder({"CoreAudio_AAC", "ffmpeg_aac"});
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_int(settings, "bitrate", target.audioKbps);
    OBSEncoderAutoRelease encoder = obs_audio_encoder_create(id.toUtf8().constData(),
                                                             "Take · transmissão (áudio)", settings, 0, nullptr);
    if (encoder)
        obs_encoder_set_audio(encoder, obs_get_audio());
    return encoder;
}

OBSServiceAutoRelease rtmpService(const StreamTarget &target)
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "server", target.server.toUtf8().constData());
    obs_data_set_string(settings, "key", target.key.toUtf8().constData());
    return obs_service_create("rtmp_custom", "Take · destino", settings, nullptr);
}

} // namespace

struct ObsStreamer::Session
{
    ObsStreamer *owner = nullptr;
    QString name;
    OBSServiceAutoRelease service;
    OBSEncoderAutoRelease video;
    OBSEncoderAutoRelease audio;
    OBSOutputAutoRelease output;
};

ObsStreamer::ObsStreamer(StateCallback onState)
    : m_onState(std::move(onState))
{
}

ObsStreamer::~ObsStreamer()
{
    for (const std::unique_ptr<Session> &session : m_sessions) {
        signal_handler_t *handler = obs_output_get_signal_handler(session->output);
        signal_handler_disconnect(handler, "start", onStarted, session.get());
        signal_handler_disconnect(handler, "stop", onStopped, session.get());
        if (obs_output_active(session->output))
            obs_output_force_stop(session->output);
    }
}

void ObsStreamer::setTargets(QList<StreamTarget> targets)
{
    m_targets = std::move(targets);
}

bool ObsStreamer::start(QString *error)
{
    if (anyActive())
        return true;
    m_sessions.clear();
    QStringList failures;
    for (const StreamTarget &target : std::as_const(m_targets)) {
        QString failure;
        std::unique_ptr<Session> session = createSession(target, &failure);
        if (session && obs_output_start(session->output)) {
            m_sessions.push_back(std::move(session));
            continue;
        }
        const char *reason = session ? obs_output_get_last_error(session->output) : nullptr;
        failures.append(tr("%1: %2").arg(target.name, reason ? QString::fromUtf8(reason) : failure));
    }
    if (!failures.isEmpty())
        *error = tr("Não foi possível transmitir para %1").arg(failures.join(QStringLiteral("; ")));
    return !m_sessions.empty();
}

void ObsStreamer::stop()
{
    for (const std::unique_ptr<Session> &session : m_sessions) {
        if (obs_output_active(session->output))
            obs_output_stop(session->output);
    }
}

std::unique_ptr<ObsStreamer::Session> ObsStreamer::createSession(const StreamTarget &target, QString *error)
{
    auto session = std::make_unique<Session>();
    session->owner = this;
    session->name = target.name;
    session->service = rtmpService(target);
    session->video = videoEncoder(target);
    session->audio = audioEncoder(target);
    session->output = obs_output_create("rtmp_output", "Take · transmissão", nullptr, nullptr);
    if (!session->service || !session->video || !session->audio || !session->output) {
        *error = tr("saída RTMP ou encoder indisponível");
        return nullptr;
    }
    obs_output_set_service(session->output, session->service);
    obs_output_set_video_encoder(session->output, session->video);
    obs_output_set_audio_encoder(session->output, session->audio, 0);
    obs_output_set_reconnect_settings(session->output, target.reconnect ? ReconnectRetries : 0,
                                      ReconnectDelaySeconds);
    signal_handler_t *handler = obs_output_get_signal_handler(session->output);
    signal_handler_connect(handler, "start", onStarted, session.get());
    signal_handler_connect(handler, "stop", onStopped, session.get());
    return session;
}

void ObsStreamer::onStarted(void *data, calldata_t *)
{
    auto *session = static_cast<Session *>(data);
    qCInfo(lcOutput) << "Transmitindo para" << session->name;
    session->owner->report({});
}

void ObsStreamer::onStopped(void *data, calldata_t *params)
{
    auto *session = static_cast<Session *>(data);
    const long long code = calldata_int(params, "code");
    const QString error = code == OBS_OUTPUT_SUCCESS
                              ? QString()
                              : tr("A transmissão para %1 caiu (código %2).").arg(session->name).arg(code);
    session->owner->report(error);
}

void ObsStreamer::report(const QString &error)
{
    m_onState(anyActive(), error);
}

bool ObsStreamer::anyActive() const
{
    for (const std::unique_ptr<Session> &session : m_sessions) {
        if (obs_output_active(session->output))
            return true;
    }
    return false;
}

} // namespace take
