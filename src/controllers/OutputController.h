#pragma once

#include "AudioMixes.h"
#include "Engine.h"

#include <QObject>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class RecordingController;
class StreamingController;
class TrainingMode;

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
    // `streaming` dá os destinos na hora de transmitir; `recording`, o arquivo ao gravar.
    OutputController(Engine *engine, StreamingController *streaming, RecordingController *recording,
                     QObject *parent = nullptr);

    bool recording() const { return m_recording; }
    bool streaming() const { return m_streaming; }
    QString recordingTime() const { return formatElapsed(m_recordingSeconds); }
    QString streamingTime() const { return formatElapsed(m_streamingSeconds); }
    // Segundos desde que a saída começou (0 parada): a precisão do relógio da barra.
    int recordingSeconds() const { return m_recordingSeconds; }
    int streamingSeconds() const { return m_streamingSeconds; }
    bool fullscreenOutput() const { return m_fullscreenOutput; }
    void setFullscreenOutput(bool on);
    // Modo treino: gravar, transmitir e o telão recusam ligar (desligar continua valendo).
    void setTrainingMode(TrainingMode *training);
    // Primeiro arquivo da gravação pedida por último (vazio antes de gravar).
    QString recordingFile() const { return m_recordingFile; }
    // Mixagens de áudio pedidas ao motor na última partida da transmissão (uma por destino) e
    // da gravação. Valem enquanto a saída está no ar: trocar a escolha no ar não muda o encoder.
    QSet<int> streamingMixes() const { return m_streamingMixes; }
    int recordingMix() const { return m_recordingMix; }

    Q_INVOKABLE void toggleRecording();
    Q_INVOKABLE void toggleStreaming();
    Q_INVOKABLE void toggleFullscreenOutput();

    static QString formatElapsed(int seconds);

signals:
    void recordingChanged();
    void streamingChanged();
    void elapsedChanged();
    void fullscreenOutputChanged();
    // Pedido recusado antes de chegar ao motor (ex.: destino sem chave).
    void failed(const QString &message);

private:
    void tick();
    void applyRecordingState(bool active);
    void applyStreamingState(bool active);
    void startStreaming();
    void startRecording();
    bool refusedInTraining();

    QPointer<Engine> m_engine;
    StreamingController *m_streamingConfig = nullptr;
    RecordingController *m_recordingConfig = nullptr;
    QPointer<TrainingMode> m_training;
    QTimer m_clock;
    bool m_recording = false;
    bool m_streaming = false;
    int m_recordingSeconds = 0;
    int m_streamingSeconds = 0;
    bool m_fullscreenOutput = false;
    QString m_recordingFile;
    QSet<int> m_streamingMixes;
    int m_recordingMix = AudioMixes::Master;
};

} // namespace fourclip
