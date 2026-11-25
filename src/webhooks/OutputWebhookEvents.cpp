#include "OutputWebhookEvents.h"

#include "Engine.h"
#include "OutputController.h"
#include "StreamingController.h"
#include "VideoSettingsController.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QUrl>

#include <cmath>

namespace fourclip {

namespace {

constexpr double BytesPerMegabyte = 1000.0 * 1000.0;

QString destinationName(const StreamDestination &destination)
{
    switch (destination.service) {
    case StreamDestination::Service::YouTube: return QStringLiteral("YouTube");
    case StreamDestination::Service::Facebook: return QStringLiteral("Facebook");
    case StreamDestination::Service::Custom: break;
    }
    const QString host = QUrl(destination.server).host();
    return host.isEmpty() ? QStringLiteral("RTMP") : host;
}

} // namespace

OutputWebhookEvents::OutputWebhookEvents(Parts parts, QObject *parent)
    : QObject(parent)
    , m_output(parts.output)
    , m_streaming(parts.streaming)
    , m_video(parts.video)
    , m_now(std::move(parts.now))
{
    Q_ASSERT(parts.engine && m_output && m_streaming && m_now);
    connect(m_output, &OutputController::streamingChanged, this, &OutputWebhookEvents::onStreamingChanged);
    connect(m_output, &OutputController::recordingChanged, this, &OutputWebhookEvents::onRecordingChanged);
    connect(parts.engine, &Engine::outputStatsUpdated, this, &OutputWebhookEvents::onOutputStats);
}

void OutputWebhookEvents::onStreamingChanged()
{
    if (m_output->streaming()) {
        m_streamStart = m_now();
        m_sawData = false;
        m_stalled = false;
        m_reconnects = 0;
        emit occurred(QStringLiteral("stream.started"), streamStartedData());
        return;
    }
    emit occurred(QStringLiteral("stream.stopped"), {{QStringLiteral("duration_s"), secondsSince(m_streamStart)}});
}

void OutputWebhookEvents::onRecordingChanged()
{
    if (m_output->recording()) {
        m_recordStart = m_now();
        m_recordFile = m_output->recordingFile();
        emit occurred(QStringLiteral("recording.started"),
            {{QStringLiteral("file"), m_recordFile},
                {QStringLiteral("format"), QFileInfo(m_recordFile).suffix().toLower()}});
        return;
    }
    emit occurred(QStringLiteral("recording.stopped"), recordingStoppedData());
}

// Um destino que parou de enviar (ou reconecta) depois de já ter enviado: avisa uma vez por queda.
void OutputWebhookEvents::onOutputStats(const OutputStats &stats)
{
    if (!m_output->streaming())
        return;
    if (stats.streamKbps > 0.0)
        m_sawData = true;
    const bool stalled = stats.stalledTargets > 0;
    if (stalled && !m_stalled && m_sawData) {
        ++m_reconnects;
        emit occurred(QStringLiteral("stream.reconnecting"),
            {{QStringLiteral("stalled_destinations"), stats.stalledTargets},
                {QStringLiteral("attempt"), m_reconnects}});
    }
    m_stalled = stalled;
}

QJsonObject OutputWebhookEvents::streamStartedData() const
{
    QJsonArray names;
    int videoKbps = 0;
    for (const StreamDestination &destination : m_streaming->settings().destinations) {
        if (!destination.enabled)
            continue;
        names.append(destinationName(destination));
        videoKbps += destination.profile().videoKbps;
    }
    // O endereço público vem do destino (Configurações › Transmissão); sem ele, null.
    const QString watchUrl = m_streaming->settings().watchUrl();
    QJsonObject data {{QStringLiteral("destinations"), names},
        {QStringLiteral("watch_url"), watchUrl.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(watchUrl)},
        {QStringLiteral("bitrate_kbps"), videoKbps}};
    if (m_video) {
        const VideoFormat &format = m_video->format();
        data.insert(QStringLiteral("resolution"), QStringLiteral("%1x%2").arg(format.width).arg(format.height));
        data.insert(QStringLiteral("fps"), format.fps);
    }
    return data;
}

QJsonObject OutputWebhookEvents::recordingStoppedData() const
{
    const QFileInfo file(m_recordFile);
    QJsonObject data {
        {QStringLiteral("file"), m_recordFile}, {QStringLiteral("duration_s"), secondsSince(m_recordStart)}};
    if (file.exists())
        data.insert(QStringLiteral("size_mb"), qint64(std::llround(double(file.size()) / BytesPerMegabyte)));
    return data;
}

qint64 OutputWebhookEvents::secondsSince(const QDateTime &start) const
{
    return start.isValid() ? start.secsTo(m_now()) : 0;
}

} // namespace fourclip
