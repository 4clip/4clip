#include "CloudUploadFeed.h"

#include "CloudUploadController.h"
#include "Engine.h"
#include "MultiCorderController.h"
#include "OutputController.h"
#include "RecordingController.h"

namespace fourclip {

CloudUploadFeed::CloudUploadFeed(const Parts &parts, QObject *parent)
    : QObject(parent)
    , m_output(parts.output)
    , m_recording(parts.recording)
    , m_cloud(parts.cloud)
{
    Q_ASSERT(parts.engine && m_output && parts.multiCorder && m_recording && m_cloud);
    connect(parts.engine, &Engine::recordingFileClosed, this,
        [this](const QString &path) { send(path, UploadJob::Kind::Program); });
    connect(parts.engine, &Engine::replaySaved, this, [this](const QString &path) { send(path, UploadJob::Kind::Replay); });
    connect(parts.multiCorder, &MultiCorderController::recorded, this,
        [this](const QStringList &paths) { sendAll(paths, UploadJob::Kind::Iso); });
    connect(m_output, &OutputController::streamingChanged, this, &CloudUploadFeed::followStreaming);
    followStreaming();
}

void CloudUploadFeed::send(const QString &path, UploadJob::Kind kind)
{
    if (!m_cloud || !m_recording)
        return;
    m_cloud->enqueue(
        UploadRequest {path, kind, m_recording->presetName(), m_recording->settings().cloudDestination});
}

void CloudUploadFeed::sendAll(const QStringList &paths, UploadJob::Kind kind)
{
    for (const QString &path : paths)
        send(path, kind);
}

void CloudUploadFeed::followStreaming()
{
    if (m_cloud && m_output)
        m_cloud->setStreaming(m_output->streaming());
}

} // namespace fourclip
