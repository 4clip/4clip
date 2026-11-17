#pragma once

#include "Engine.h"

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace take {

// Saídas: gravação, transmissão e program em tela cheia no telão.
// Gravar e transmitir são pedidos ao motor; o estado só muda quando o motor confirma.
class OutputController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(bool recording READ recording NOTIFY recordingChanged)
    Q_PROPERTY(bool streaming READ streaming NOTIFY streamingChanged)
    Q_PROPERTY(QString recordingTime READ recordingTime NOTIFY elapsedChanged)
    Q_PROPERTY(QString streamingTime READ streamingTime NOTIFY elapsedChanged)
    Q_PROPERTY(bool fullscreenOutput READ fullscreenOutput WRITE setFullscreenOutput NOTIFY fullscreenOutputChanged)

public:
    explicit OutputController(Engine *engine, QObject *parent = nullptr);

    bool recording() const { return m_recording; }
    bool streaming() const { return m_streaming; }
    QString recordingTime() const { return formatElapsed(m_recordingSeconds); }
    QString streamingTime() const { return formatElapsed(m_streamingSeconds); }
    bool fullscreenOutput() const { return m_fullscreenOutput; }
    void setFullscreenOutput(bool on);

    Q_INVOKABLE void toggleRecording();
    Q_INVOKABLE void toggleStreaming();
    Q_INVOKABLE void toggleFullscreenOutput();

    static QString formatElapsed(int seconds);

signals:
    void recordingChanged();
    void streamingChanged();
    void elapsedChanged();
    void fullscreenOutputChanged();

private:
    void tick();
    void applyRecordingState(bool active);
    void applyStreamingState(bool active);

    QPointer<Engine> m_engine;
    QTimer m_clock;
    bool m_recording = false;
    bool m_streaming = false;
    int m_recordingSeconds = 0;
    int m_streamingSeconds = 0;
    bool m_fullscreenOutput = false;
};

} // namespace take
