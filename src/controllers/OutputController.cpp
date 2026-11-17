#include "OutputController.h"

#include "Logging.h"

namespace take {

OutputController::OutputController(Engine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
    Q_ASSERT(engine);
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
    m_recording = !m_recording;
    if (m_recording)
        m_recordingSeconds = 0;
    m_engine->setRecording(m_recording);
    qCInfo(lcOutput) << "Gravação:" << m_recording;
    emit recordingChanged();
    emit elapsedChanged();
}

void OutputController::toggleStreaming()
{
    m_streaming = !m_streaming;
    if (m_streaming)
        m_streamingSeconds = 0;
    m_engine->setStreaming(m_streaming);
    qCInfo(lcOutput) << "Transmissão:" << m_streaming;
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
