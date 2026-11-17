#include "OutputController.h"

#include "Logging.h"
#include "StreamingController.h"

namespace take {

OutputController::OutputController(Engine *engine, StreamingController *streaming, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_streamingConfig(streaming)
{
    Q_ASSERT(engine && streaming);
    // O estado mostrado é o que o motor confirma, não o que foi pedido.
    connect(engine, &Engine::recordingStateChanged, this, &OutputController::applyRecordingState);
    connect(engine, &Engine::streamingStateChanged, this, &OutputController::applyStreamingState);
    m_clock.setInterval(1000);
    connect(&m_clock, &QTimer::timeout, this, &OutputController::tick);
    m_clock.start();
}

void OutputController::setFullscreenOutput(bool on)
{
    if (m_fullscreenOutput == on)
        return;
    m_fullscreenOutput = on;
    qCInfo(lcOutput) << "Tela cheia no telão:" << on;
    emit fullscreenOutputChanged();
}

void OutputController::toggleRecording()
{
    qCInfo(lcOutput) << "Pedido de gravação:" << !m_recording;
    m_engine->setRecording(!m_recording);
}

void OutputController::toggleStreaming()
{
    qCInfo(lcOutput) << "Pedido de transmissão:" << !m_streaming;
    if (m_streaming)
        m_engine->setStreaming(false);
    else
        startStreaming();
}

// Só pede ao motor quando todos os destinos ligados estão prontos (servidor e chave).
void OutputController::startStreaming()
{
    QString error;
    const QList<StreamTarget> targets = m_streamingConfig->targets(&error);
    if (targets.isEmpty()) {
        emit failed(error);
        return;
    }
    m_engine->setStreamTargets(targets);
    m_engine->setStreaming(true);
    if (m_streamingConfig->recordWithStream() && !m_recording)
        m_engine->setRecording(true);
}

void OutputController::applyRecordingState(bool active)
{
    if (m_recording == active)
        return;
    m_recording = active;
    if (active)
        m_recordingSeconds = 0;
    emit recordingChanged();
    emit elapsedChanged();
}

void OutputController::applyStreamingState(bool active)
{
    if (m_streaming == active)
        return;
    m_streaming = active;
    if (active)
        m_streamingSeconds = 0;
    emit streamingChanged();
    emit elapsedChanged();
}

void OutputController::toggleFullscreenOutput()
{
    setFullscreenOutput(!m_fullscreenOutput);
}

QString OutputController::formatElapsed(int seconds)
{
    return QStringLiteral("%1:%2:%3")
        .arg(seconds / 3600, 2, 10, QLatin1Char('0'))
        .arg((seconds / 60) % 60, 2, 10, QLatin1Char('0'))
        .arg(seconds % 60, 2, 10, QLatin1Char('0'));
}

void OutputController::tick()
{
    if (!m_recording && !m_streaming)
        return;
    if (m_recording)
        ++m_recordingSeconds;
    if (m_streaming)
        ++m_streamingSeconds;
    emit elapsedChanged();
}

} // namespace take
