#include "ObsRecorder.h"

#include "Logging.h"
#include "ObsProgramEncoders.h"

#include <QCoreApplication>
#include <QTimer>

#include <utility>

namespace take {

namespace {

// MP4/MOV fragmentado: o arquivo continua tocável mesmo se o computador travar no meio.
constexpr const char *Fragmented = "movflags=frag_keyframe+empty_moov+delay_moov";

// Nosso padrão de nome para o formato da libobs nas partes seguintes da gravação dividida.
QString obsFormat(QString pattern)
{
    pattern.replace(QLatin1String("%"), QLatin1String("%%"));
    pattern.replace(QLatin1String("{data}"), QLatin1String("%CCYY-%MM-%DD"));
    pattern.replace(QLatin1String("{hora}"), QLatin1String("%hh-%mm-%ss"));
    return pattern;
}

QString tr(const char *text)
{
    return QCoreApplication::translate("ObsRecorder", text);
}

} // namespace

ObsRecorder::Callbacks ObsRecorder::reportingTo(Engine *engine)
{
    Callbacks callbacks;
    callbacks.onState = [engine](bool active, const QString &failure) {
        QMetaObject::invokeMethod(engine, [engine, active, failure] {
            if (!failure.isEmpty())
                emit engine->errorOccurred(failure);
            emit engine->recordingStateChanged(active);
        }, Qt::QueuedConnection);
    };
    callbacks.onPartClosed = [engine](const QString &path) {
        QMetaObject::invokeMethod(engine, [engine, path] {
            QTimer::singleShot(PartSettleMs, engine, [engine, path] { emit engine->recordingFileClosed(path); });
        }, Qt::QueuedConnection);
    };
    callbacks.onLastClosed = [engine](const QString &path) {
        QMetaObject::invokeMethod(engine, [engine, path] { emit engine->recordingFileClosed(path); }, Qt::QueuedConnection);
    };
    return callbacks;
}

ObsRecorder::ObsRecorder(ObsProgramEncoders &encoders, Callbacks callbacks)
    : m_encoders(encoders)
    , m_callbacks(std::move(callbacks))
{
}

ObsRecorder::~ObsRecorder()
{
    if (!m_output)
        return;
    signal_handler_t *handler = obs_output_get_signal_handler(m_output);
    signal_handler_disconnect(handler, "start", onStarted, this);
    signal_handler_disconnect(handler, "stop", onStopped, this);
    signal_handler_disconnect(handler, "file_changed", onFileChanged, this);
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
        connectSignals();
    }

    configureMuxer(target);
    obs_output_set_video_encoder(m_output, m_video);
    obs_output_set_audio_encoder(m_output, m_audio, 0);

    takeCurrentFile(target.path);
    if (!obs_output_start(m_output)) {
        const char *reason = obs_output_get_last_error(m_output);
        *error = tr("A gravação não iniciou: %1").arg(reason ? QString::fromUtf8(reason) : tr("motivo desconhecido"));
        return false;
    }
    qCInfo(lcOutput) << "Gravando em" << target.path;
    return true;
}

void ObsRecorder::connectSignals()
{
    signal_handler_t *handler = obs_output_get_signal_handler(m_output);
    signal_handler_connect(handler, "start", onStarted, this);
    signal_handler_connect(handler, "stop", onStopped, this);
    signal_handler_connect(handler, "file_changed", onFileChanged, this);
}

// Troca o arquivo atual e devolve o anterior.
QString ObsRecorder::takeCurrentFile(const QString &next)
{
    const std::lock_guard lock(m_fileLock);
    return std::exchange(m_currentFile, next);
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
    recorder->m_callbacks.onState(true, {});
}

void ObsRecorder::onStopped(void *data, calldata_t *params)
{
    auto *recorder = static_cast<ObsRecorder *>(data);
    const long long code = calldata_int(params, "code");
    const QString error = code == OBS_OUTPUT_SUCCESS ? QString() : tr("A gravação parou com erro (código %1).").arg(code);
    const QString last = recorder->takeCurrentFile({});
    if (error.isEmpty() && !last.isEmpty())
        recorder->m_callbacks.onLastClosed(last);
    recorder->m_callbacks.onState(false, error);
}

// "file_changed" (calldata "next_file"): a parte anterior é a que fechou.
void ObsRecorder::onFileChanged(void *data, calldata_t *params)
{
    auto *recorder = static_cast<ObsRecorder *>(data);
    const char *next = calldata_string(params, "next_file");
    const QString closed = recorder->takeCurrentFile(next ? QString::fromUtf8(next) : QString());
    if (!closed.isEmpty())
        recorder->m_callbacks.onPartClosed(closed);
}

bool ObsRecorder::prepareEncoders(const RecordingTarget &target, QString *error)
{
    m_video = m_encoders.video({target.codec, target.videoKbps, target.audioKbps});
    m_audio = m_encoders.audio(target.audioKbps);
    if (!m_video || !m_audio) {
        *error = tr("Nenhum encoder de vídeo ou áudio disponível para gravar neste formato.");
        return false;
    }
    return true;
}

} // namespace take
