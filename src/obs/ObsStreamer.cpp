#include "ObsStreamer.h"

#include "Logging.h"
#include "ObsEncoderScaling.h"
#include "ObsEncoders.h"
#include "ObsPlatformNames.h"

#include <QCoreApplication>
#include <QStringList>

#include <algorithm>
#include <atomic>
#include <utility>

namespace fourclip {

namespace {

constexpr int ReconnectRetries = 120; // 120 × 5 s = 10 minutos tentando
constexpr int ReconnectDelaySeconds = 5;
constexpr int KeyframeSeconds = 2; // exigido por YouTube e Facebook
constexpr double BitsPerByte = 8.0;

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(ObsStreamer)
};

// H.264 da transmissão: o de hardware do sistema primeiro quando pedido; senão o x264 primeiro.
QStringList h264Candidates(bool hardwareFirst)
{
    QStringList hardware;
    for (const char *id : ObsPlatformNames::HardwareH264)
        hardware.append(QString::fromLatin1(id));
    const QString software = QString::fromLatin1(ObsPlatformNames::SoftwareH264);
    return hardwareFirst ? hardware + QStringList{software} : QStringList{software} + hardware;
}

QString firstEncoder(const QStringList &candidates)
{
    QStringList available;
    const char *id = nullptr;
    for (size_t index = 0; obs_enum_encoder_types(index, &id); ++index)
        available.append(QString::fromUtf8(id));
    for (const QString &candidate : candidates) {
        if (available.contains(candidate))
            return candidate;
    }
    return {};
}

OBSEncoderAutoRelease videoEncoder(const StreamTarget &target, obs_scale_type scaleType)
{
    const QString id = firstEncoder(h264Candidates(target.hardwareEncoder));
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_int(settings, "bitrate", target.videoKbps);
    obs_data_set_string(settings, "rate_control", "CBR");
    obs_data_set_int(settings, "keyint_sec", KeyframeSeconds);
    OBSEncoderAutoRelease encoder = obs_video_encoder_create(id.toUtf8().constData(), "4clip · transmissão (vídeo)",
                                                            settings, nullptr);
    if (encoder) {
        obs_encoder_set_video(encoder, obs_get_video()); // antes da escala: ela compara com o vídeo
        ObsEncoderScaling::apply(encoder, target.width, target.height, scaleType);
    }
    return encoder;
}

OBSServiceAutoRelease rtmpService(const StreamTarget &target)
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "server", target.server.toUtf8().constData());
    obs_data_set_string(settings, "key", target.key.toUtf8().constData());
    return obs_service_create("rtmp_custom", "4clip · destino", settings, nullptr);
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
    quint64 lastBytes = 0;
    bool sampled = false; // a primeira amostra só guarda a referência
    // Marcado no sinal "stop". A libobs manda o sinal antes de a saída deixar de estar ativa
    // (obs_output_active ainda é true nessa hora); vem de uma thread dela.
    std::atomic_bool stopped = false;

    bool onAir() const { return !stopped && obs_output_active(output); }
};

ObsStreamer::ObsStreamer(StateCallback onState, audio_t *masterAudio)
    : m_onState(std::move(onState))
    , m_masterAudio(masterAudio)
{
}

ObsStreamer::~ObsStreamer()
{
    releaseSessions();
}

// Desliga os sinais antes de soltar as sessões: uma saída que ainda termina de parar não chama
// de volta uma sessão que já não existe.
void ObsStreamer::releaseSessions()
{
    for (const std::unique_ptr<Session> &session : m_sessions) {
        signal_handler_t *handler = obs_output_get_signal_handler(session->output);
        signal_handler_disconnect(handler, "start", onStarted, session.get());
        signal_handler_disconnect(handler, "stop", onStopped, session.get());
        if (obs_output_active(session->output))
            obs_output_force_stop(session->output);
    }
    m_sessions.clear();
}

void ObsStreamer::setTargets(QList<StreamTarget> targets)
{
    m_targets = std::move(targets);
}

bool ObsStreamer::start(QString *error)
{
    if (anyActive())
        return true;
    releaseSessions();
    QStringList failures;
    for (const StreamTarget &target : std::as_const(m_targets)) {
        QString failure;
        std::unique_ptr<Session> session = createSession(target, &failure);
        if (session && obs_output_start(session->output)) {
            m_sessions.push_back(std::move(session));
            continue;
        }
        const char *reason = session ? obs_output_get_last_error(session->output) : nullptr;
        failures.append(Text::tr("%1: %2").arg(target.name, reason ? QString::fromUtf8(reason) : failure));
    }
    if (!failures.isEmpty())
        *error = Text::tr("Não foi possível transmitir para %1").arg(failures.join(QStringLiteral("; ")));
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
    session->video = videoEncoder(target, m_scaleType);
    session->audio = ObsEncoders::createAudio(target.audioKbps, target.audioMix, "4clip · transmissão (áudio)",
                                              m_masterAudio);
    session->output = obs_output_create("rtmp_output", "4clip · transmissão", nullptr, nullptr);
    if (!session->service || !session->video || !session->audio || !session->output) {
        *error = Text::tr("saída RTMP ou encoder indisponível");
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
    session->stopped = true;
    const long long code = calldata_int(params, "code");
    const QString error = code == OBS_OUTPUT_SUCCESS
                              ? QString()
                              : Text::tr("A transmissão para %1 caiu (código %2).").arg(session->name).arg(code);
    session->owner->report(error);
}

void ObsStreamer::report(const QString &error)
{
    m_onState(anyActive(), error);
}

OutputStats ObsStreamer::stats()
{
    OutputStats stats;
    quint64 totalBytes = 0;
    for (const std::unique_ptr<Session> &session : m_sessions) {
        if (!obs_output_active(session->output))
            continue;
        const quint64 bytes = obs_output_get_total_bytes(session->output);
        if (obs_output_reconnecting(session->output) || (session->sampled && bytes <= session->lastBytes))
            ++stats.stalledTargets;
        session->lastBytes = bytes;
        session->sampled = true;
        totalBytes += bytes;
        stats.droppedFrames += obs_output_get_frames_dropped(session->output);
        stats.totalFrames += obs_output_get_total_frames(session->output);
    }
    stats.streamKbps = sampleKbps(totalBytes);
    return stats;
}

// Bytes por milissegundo × 8 = kbit/s. Total menor que o anterior (destinos recriados ao
// transmitir de novo, ou um que parou) não dá taxa válida: a amostra vale 0 e recomeça dali.
double ObsStreamer::sampleKbps(quint64 totalBytes)
{
    const qint64 elapsedMs = m_sinceLastSample.isValid() ? m_sinceLastSample.restart() : 0;
    if (!m_sinceLastSample.isValid())
        m_sinceLastSample.start();
    const bool comparable = elapsedMs > 0 && totalBytes >= m_lastTotalBytes;
    const double kbps = comparable ? double(totalBytes - m_lastTotalBytes) * BitsPerByte / double(elapsedMs) : 0.0;
    m_lastTotalBytes = totalBytes;
    return kbps;
}

bool ObsStreamer::anyActive() const
{
    return std::any_of(m_sessions.cbegin(), m_sessions.cend(),
                       [](const std::unique_ptr<Session> &session) { return session->onAir(); });
}

} // namespace fourclip
