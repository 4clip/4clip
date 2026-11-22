#include "ObsIsoRecorder.h"

#include "Logging.h"
#include "ObsEncoders.h"
#include "ObsProgramEncoders.h"

#include <algorithm>

namespace take {

namespace {

// MP4/MOV fragmentado, como a gravação do program: o arquivo toca mesmo se o Mac travar.
constexpr const char *Fragmented = "movflags=frag_keyframe+empty_moov+delay_moov";
constexpr uint32_t SceneChannel = 0;

} // namespace

ObsIsoRecorder::Callbacks ObsIsoRecorder::reportingTo(Engine *engine)
{
    return {[engine](bool active) { emit engine->isoRecordingStateChanged(active); },
            [engine](InputId input, const QString &reason) { emit engine->isoRecordingFailed(input, reason); }};
}

ObsIsoRecorder::ObsIsoRecorder(ObsProgramEncoders &encoders, Callbacks callbacks, QObject *parent)
    : QObject(parent)
    , m_encoders(encoders)
    , m_callbacks(std::move(callbacks))
{
}

// Fechando o Take no meio: corta as saídas (sem esperar o "stop") e solta tudo na ordem.
ObsIsoRecorder::~ObsIsoRecorder()
{
    for (const std::unique_ptr<Track> &track : m_tracks)
        close(*track);
}

void ObsIsoRecorder::start(const QList<IsoTarget> &targets, const OutputEncoding &encoding, const SceneLookup &scenes)
{
    if (active())
        return;
    m_audio = m_encoders.audio(encoding.audioKbps, encoding.audioMix);
    for (const IsoTarget &target : targets) {
        auto track = std::make_unique<Track>();
        QString error;
        if (!m_audio)
            error = tr("nenhum encoder de áudio disponível");
        else if (startTrack(*track, target, encoding, scenes(target.input), &error))
            m_tracks.push_back(std::move(track));
        if (!error.isEmpty()) {
            release(*track);
            m_callbacks.failed(target.input, error);
        }
    }
    if (m_tracks.empty())
        m_audio = nullptr;
    qCInfo(lcOutput) << "MultiCorder na libobs:" << m_tracks.size() << "de" << targets.size() << "arquivos";
    m_callbacks.state(active());
}

bool ObsIsoRecorder::startTrack(Track &track, const IsoTarget &target, const OutputEncoding &encoding,
                                obs_source_t *scene, QString *error)
{
    track.owner = this;
    track.serial = m_nextSerial++;
    track.input = target.input;
    if (!scene) {
        *error = tr("o input não existe no motor");
        return false;
    }
    return attachVideo(track, encoding, scene, error) && openOutput(track, target, error);
}

// O vídeo do input: a cena dele num obs_view, renderizada no mesmo formato do program.
bool ObsIsoRecorder::attachVideo(Track &track, const OutputEncoding &encoding, obs_source_t *scene, QString *error)
{
    obs_video_info ovi{};
    if (!obs_get_video_info(&ovi)) {
        *error = tr("o vídeo da libobs não está pronto");
        return false;
    }
    track.view = obs_view_create();
    obs_view_set_source(track.view, SceneChannel, scene);
    video_t *video = obs_view_add2(track.view, &ovi);
    if (!video) {
        *error = tr("não foi possível criar o vídeo do input");
        return false;
    }
    track.video = ObsEncoders::createVideo(encoding, "Take · ISO vídeo", video);
    if (!track.video) {
        *error = tr("nenhum encoder de vídeo disponível neste formato");
        return false;
    }
    return true;
}

bool ObsIsoRecorder::openOutput(Track &track, const IsoTarget &target, QString *error)
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "path", target.path.toUtf8().constData());
    obs_data_set_string(settings, "muxer_settings", Fragmented);
    track.output = obs_output_create("ffmpeg_muxer", "Take · ISO", settings, nullptr);
    if (!track.output) {
        *error = tr("a saída de gravação (ffmpeg_muxer) não está disponível");
        return false;
    }
    signal_handler_connect(obs_output_get_signal_handler(track.output), "stop", onStopped, &track);
    obs_output_set_video_encoder(track.output, track.video);
    obs_output_set_audio_encoder(track.output, m_audio, 0);
    if (!obs_output_start(track.output)) {
        const char *reason = obs_output_get_last_error(track.output);
        *error = reason ? QString::fromUtf8(reason) : tr("a saída não iniciou");
        signal_handler_disconnect(obs_output_get_signal_handler(track.output), "stop", onStopped, &track);
        return false;
    }
    track.running = true;
    qCInfo(lcOutput) << "ISO do input" << target.input << "em" << target.path;
    return true;
}

void ObsIsoRecorder::stop()
{
    for (const std::unique_ptr<Track> &track : m_tracks) {
        if (track->running)
            obs_output_stop(track->output);
    }
}

void ObsIsoRecorder::dropInput(InputId input)
{
    const auto found = std::find_if(m_tracks.begin(), m_tracks.end(),
                                    [input](const std::unique_ptr<Track> &each) { return each->input == input; });
    if (found == m_tracks.end())
        return;
    const bool wasRunning = (*found)->running;
    close(**found);
    m_tracks.erase(found);
    qCInfo(lcOutput) << "ISO do input" << input << "fechado: input apagado";
    if (wasRunning)
        m_callbacks.failed(input, tr("o input foi apagado"));
    if (!anyRunning())
        finish();
}

void ObsIsoRecorder::abort()
{
    if (active())
        finish();
}

// Para (sem esperar o "stop": obs_output_force_stop) e solta. Depois do disconnect nenhum
// aviso da libobs usa mais o Track.
void ObsIsoRecorder::close(Track &track)
{
    if (track.output) {
        signal_handler_disconnect(obs_output_get_signal_handler(track.output), "stop", onStopped, &track);
        if (obs_output_active(track.output))
            obs_output_force_stop(track.output);
    }
    release(track);
}

// Ordem segura: a saída (já parada) e o encoder saem antes do vídeo do view; obs_view_remove
// tira o vídeo do laço de render (a libobs o libera na thread de vídeo) e só então o view é
// destruído, soltando a cena.
void ObsIsoRecorder::release(Track &track)
{
    track.output = nullptr;
    track.video = nullptr;
    if (!track.view)
        return;
    obs_view_set_source(track.view, SceneChannel, nullptr);
    obs_view_remove(track.view);
    obs_view_destroy(track.view);
    track.view = nullptr;
}

// Thread da libobs.
void ObsIsoRecorder::onStopped(void *data, calldata_t *params)
{
    const auto *track = static_cast<const Track *>(data);
    const long long code = calldata_int(params, "code");
    ObsIsoRecorder *owner = track->owner;
    const quint64 serial = track->serial;
    QMetaObject::invokeMethod(owner, [owner, serial, code] { owner->trackStopped(serial, code); }, Qt::QueuedConnection);
}

void ObsIsoRecorder::trackStopped(quint64 serial, long long code)
{
    const auto found = std::find_if(m_tracks.cbegin(), m_tracks.cend(),
                                    [serial](const std::unique_ptr<Track> &each) { return each->serial == serial; });
    if (found == m_tracks.cend() || !(*found)->running)
        return;
    (*found)->running = false;
    if (code != OBS_OUTPUT_SUCCESS)
        m_callbacks.failed((*found)->input, tr("parou com erro (código %1)").arg(code));
    if (!anyRunning())
        finish();
}

bool ObsIsoRecorder::anyRunning() const
{
    return std::any_of(m_tracks.cbegin(), m_tracks.cend(),
                       [](const std::unique_ptr<Track> &each) { return each->running; });
}

void ObsIsoRecorder::finish()
{
    for (const std::unique_ptr<Track> &track : m_tracks)
        close(*track);
    m_tracks.clear();
    m_audio = nullptr;
    qCInfo(lcOutput) << "MultiCorder parado";
    m_callbacks.state(false);
}

} // namespace take
