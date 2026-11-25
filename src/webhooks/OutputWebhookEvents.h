#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QObject>

#include <functional>

namespace fourclip {

class Engine;
class OutputController;
class StreamingController;
class VideoSettingsController;
struct OutputStats;

// Eventos de webhook das saídas: stream.started, stream.stopped, stream.reconnecting,
// recording.started e recording.stopped. Segue o estado que o motor confirma (OutputController),
// não o pedido do operador.
class OutputWebhookEvents : public QObject
{
    Q_OBJECT

public:
    struct Parts
    {
        Engine *engine = nullptr;
        OutputController *output = nullptr;
        StreamingController *streaming = nullptr;
        VideoSettingsController *video = nullptr; // opcional: resolução e FPS em stream.started
        std::function<QDateTime()> now;
    };

    explicit OutputWebhookEvents(Parts parts, QObject *parent = nullptr);

signals:
    void occurred(const QString &event, const QJsonObject &data);

private:
    void onStreamingChanged();
    void onRecordingChanged();
    void onOutputStats(const OutputStats &stats);
    QJsonObject streamStartedData() const;
    QJsonObject recordingStoppedData() const;
    qint64 secondsSince(const QDateTime &start) const;

    OutputController *m_output = nullptr;
    StreamingController *m_streaming = nullptr;
    VideoSettingsController *m_video = nullptr;
    std::function<QDateTime()> m_now;
    QDateTime m_streamStart;
    QDateTime m_recordStart;
    QString m_recordFile;
    // Reconexão: só depois de ter enviado algo (o começo da transmissão também fica parado).
    bool m_sawData = false;
    bool m_stalled = false;
    int m_reconnects = 0;
};

} // namespace fourclip
