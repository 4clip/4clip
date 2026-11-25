#include "ObsReplayBuffer.h"

#include "Logging.h"
#include "ObsEncoders.h"
#include "ObsProgramEncoders.h"

#include <QFileInfo>

namespace fourclip {

namespace {

constexpr int SaveTimeoutMs = 20000;
// Teto de memória com folga sobre a estimativa (taxa × segundos): quem limita é o tempo.
constexpr int SizeMarginFactor = 2;
constexpr int SizeMarginMegabytes = 64;
constexpr double KbpsToMegabytesPerSecond = 1.0 / 8.0 / 1000.0;

// O nome do arquivo vira o "format" da libobs, onde % abre uma variável de data.
QString literalFormat(QString name)
{
    return name.replace(QLatin1String("%"), QLatin1String("%%"));
}

} // namespace

ObsReplayBuffer::Callbacks ObsReplayBuffer::reportingTo(Engine *engine)
{
    return {[engine](bool active) { emit engine->replayBufferStateChanged(active); },
            [engine](const QString &path) { emit engine->replaySaved(path); },
            [engine](const QString &reason) { emit engine->replayFailed(reason); },
            [engine](const QString &message) { emit engine->errorOccurred(message); }};
}

ObsReplayBuffer::ObsReplayBuffer(ObsProgramEncoders &encoders, Callbacks callbacks, QObject *parent)
    : QObject(parent)
    , m_encoders(encoders)
    , m_callbacks(std::move(callbacks))
{
    m_saveTimeout.setSingleShot(true);
    m_saveTimeout.setInterval(SaveTimeoutMs);
    connect(&m_saveTimeout, &QTimer::timeout, this, [this] {
        qCWarning(lcOutput) << "Replay: a libobs não avisou o arquivo salvo em" << SaveTimeoutMs << "ms";
        m_callbacks.failed(tr("o arquivo não ficou pronto a tempo; tente salvar o replay de novo"));
    });
}

ObsReplayBuffer::~ObsReplayBuffer()
{
    if (!m_output)
        return;
    disconnectSignals();
    if (obs_output_active(m_output))
        obs_output_force_stop(m_output);
}

void ObsReplayBuffer::start(int seconds, const OutputEncoding &encoding)
{
    if (m_running)
        return;
    m_stopping = false;
    m_seconds = seconds;
    m_encoding = encoding;
    QString error;
    if (createOutput(seconds, encoding, &error) && !obs_output_start(m_output)) {
        const char *reason = obs_output_get_last_error(m_output);
        error = tr("O replay não iniciou: %1").arg(reason ? QString::fromUtf8(reason) : tr("motivo desconhecido"));
    }
    if (!error.isEmpty()) {
        m_callbacks.error(error);
        m_callbacks.state(false);
        return;
    }
    m_running = true;
    qCInfo(lcOutput) << "Replay na libobs:" << seconds << "s";
}

// Saída nova a cada início (duração e qualidade podem ter mudado); os encoders são os do
// program para essa qualidade.
bool ObsReplayBuffer::createOutput(int seconds, const OutputEncoding &encoding, QString *error)
{
    release();
    m_video = m_encoders.video(encoding);
    m_audio = m_encoders.audio(encoding.audioKbps, encoding.audioMix);
    if (!m_video || !m_audio) {
        *error = tr("Nenhum encoder de vídeo ou áudio disponível para o replay.");
        return false;
    }
    const int kbps = ObsEncoders::expectedVideoKbps(encoding) + encoding.audioKbps;
    const double megabytes = kbps * KbpsToMegabytesPerSecond * seconds;
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_int(settings, "max_time_sec", seconds);
    obs_data_set_int(settings, "max_size_mb", qRound(megabytes) * SizeMarginFactor + SizeMarginMegabytes);
    obs_data_set_bool(settings, "allow_spaces", true);
    m_output = obs_output_create("replay_buffer", "4clip · replay", settings, nullptr);
    if (!m_output) {
        qCWarning(lcOutput) << "Replay: obs_output_create(replay_buffer) falhou";
        *error = tr("A saída de replay não está disponível.");
        return false;
    }
    connectSignals();
    obs_output_set_video_encoder(m_output, m_video);
    obs_output_set_audio_encoder(m_output, m_audio, 0);
    return true;
}

// Já parado (nunca começou ou caiu): avisa na hora, quem pediu espera a confirmação.
void ObsReplayBuffer::stop()
{
    if (!active()) {
        m_callbacks.state(false);
        return;
    }
    m_stopping = true;
    obs_output_stop(m_output);
}

// Sem os sinais ligados, a saída solta não avisa ninguém.
void ObsReplayBuffer::release()
{
    if (m_output)
        disconnectSignals();
    ++m_generation;
    m_output = nullptr;
    m_video = nullptr;
    m_audio = nullptr;
}

bool ObsReplayBuffer::active() const
{
    return m_running;
}

void ObsReplayBuffer::whileStopped(const std::function<void()> &work)
{
    if (!active()) {
        work();
        return;
    }
    qCInfo(lcOutput) << "Replay parado para trocar o vídeo";
    // Soltar a saída ativa espera a parada de verdade (obs_output_destroy), e com ela os
    // encoders param de usar o vídeo; um stop comum só pararia no próximo quadro. Sem os sinais
    // ligados, quem pediu o replay continua vendo-o ligado.
    release();
    m_running = false;
    abandonSave();
    work();
    if (!m_stopping) {
        start(m_seconds, m_encoding);
        return;
    }
    m_stopping = false;
    m_callbacks.state(false);
}

void ObsReplayBuffer::abandonSave()
{
    if (!m_saveTimeout.isActive())
        return;
    m_saveTimeout.stop();
    m_callbacks.failed(tr("o replay parou antes de terminar o arquivo"));
}

// A libobs monta o nome na hora de gravar (pasta + "format" + extensão): o caminho escolhido
// pelo 4clip entra como texto fixo.
void ObsReplayBuffer::save(const QString &path)
{
    if (!active()) {
        m_callbacks.failed(tr("o replay está desligado"));
        return;
    }
    if (m_saveTimeout.isActive()) {
        m_callbacks.failed(tr("o replay anterior ainda está sendo salvo"));
        return;
    }
    const QFileInfo file(path);
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "directory", file.absolutePath().toUtf8().constData());
    obs_data_set_string(settings, "format", literalFormat(file.completeBaseName()).toUtf8().constData());
    obs_data_set_string(settings, "extension", file.suffix().toUtf8().constData());
    obs_output_update(m_output, settings);

    calldata_t data{};
    proc_handler_call(obs_output_get_proc_handler(m_output), "save", &data);
    calldata_free(&data);
    m_saveTimeout.start();
}

void ObsReplayBuffer::connectSignals()
{
    signal_handler_t *handler = obs_output_get_signal_handler(m_output);
    signal_handler_connect(handler, "start", onStarted, this);
    signal_handler_connect(handler, "stop", onStopped, this);
    signal_handler_connect(handler, "saved", onSaved, this);
}

void ObsReplayBuffer::disconnectSignals()
{
    signal_handler_t *handler = obs_output_get_signal_handler(m_output);
    signal_handler_disconnect(handler, "start", onStarted, this);
    signal_handler_disconnect(handler, "stop", onStopped, this);
    signal_handler_disconnect(handler, "saved", onSaved, this);
}

// Os três abaixo chegam de threads da libobs. A geração é lida aqui: um aviso de uma saída já
// solta (release) chega depois à thread do Qt e é ignorado.
void ObsReplayBuffer::onStarted(void *data, calldata_t *)
{
    auto *buffer = static_cast<ObsReplayBuffer *>(data);
    buffer->post([buffer] { buffer->m_callbacks.state(true); });
}

void ObsReplayBuffer::onStopped(void *data, calldata_t *params)
{
    auto *buffer = static_cast<ObsReplayBuffer *>(data);
    const long long code = calldata_int(params, "code");
    buffer->post([buffer, code] { buffer->reportStopped(code); });
}

void ObsReplayBuffer::post(const std::function<void()> &work)
{
    const quint64 generation = m_generation.load();
    QMetaObject::invokeMethod(
        this,
        [this, generation, work] {
            if (generation == m_generation.load())
                work();
        },
        Qt::QueuedConnection);
}

// Parada pedida ou queda: uma queda (sem ninguém salvar) vira aviso para o operador, com o
// código da libobs só no log.
void ObsReplayBuffer::reportStopped(long long code)
{
    m_running = false;
    m_stopping = false;
    abandonSave();
    if (code != OBS_OUTPUT_SUCCESS) {
        qCWarning(lcOutput) << "Replay parou com erro, código" << code;
        m_callbacks.error(tr("O replay parou de guardar os últimos segundos. Desligue e ligue de novo em "
                             "Configurações › Gravação."));
    }
    m_callbacks.state(false);
}

void ObsReplayBuffer::onSaved(void *data, calldata_t *)
{
    auto *buffer = static_cast<ObsReplayBuffer *>(data);
    buffer->post([buffer] { buffer->reportSaved(); });
}

void ObsReplayBuffer::reportSaved()
{
    m_saveTimeout.stop();
    calldata_t data{};
    proc_handler_call(obs_output_get_proc_handler(m_output), "get_last_replay", &data);
    const char *path = calldata_string(&data, "path");
    const QString saved = path ? QString::fromUtf8(path) : QString();
    calldata_free(&data);
    qCInfo(lcOutput) << "Replay salvo em" << saved;
    m_callbacks.saved(saved);
}

} // namespace fourclip
