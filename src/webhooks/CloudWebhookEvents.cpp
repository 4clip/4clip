#include "CloudWebhookEvents.h"

#include "CloudSettings.h"
#include "CloudUploadController.h"

#include <cmath>

namespace fourclip {

namespace {

constexpr double BytesPerMegabyte = 1000.0 * 1000.0;

const QString UploadedEvent = QStringLiteral("recording.uploaded");
const QString FailedEvent = QStringLiteral("recording.upload_failed");

// Arquivo, tipo, preset e tamanho: o que os dois eventos têm em comum.
QJsonObject fileData(const UploadJob &job)
{
    return {
        {QStringLiteral("file"), job.filePath},
        {QStringLiteral("kind"), UploadJob::kindName(job.kind)},
        {QStringLiteral("preset"), job.presetName},
        {QStringLiteral("size_bytes"), job.size},
        {QStringLiteral("size_mb"), qint64(std::llround(double(job.size) / BytesPerMegabyte))},
        {QStringLiteral("provider"), job.destinationId},
    };
}

} // namespace

CloudWebhookEvents::CloudWebhookEvents(CloudUploadController *cloud, QObject *parent)
    : QObject(parent)
{
    connect(cloud, &CloudUploadController::uploaded, this,
        [this](const UploadJob &job) { emit occurred(UploadedEvent, uploadedData(job)); });
    connect(cloud, &CloudUploadController::uploadFailed, this,
        [this](const UploadJob &job) { emit occurred(FailedEvent, failedData(job)); });
}

QJsonObject CloudWebhookEvents::uploadedData(const UploadJob &job)
{
    QJsonObject data = fileData(job);
    const CloudLocation &location = job.location;
    if (location.provider == CloudSettings::driveId()) {
        data.insert(QStringLiteral("folder"), location.container);
        data.insert(QStringLiteral("file_id"), location.path);
        data.insert(QStringLiteral("link"), location.link);
    } else {
        data.insert(QStringLiteral("bucket"), location.container);
        data.insert(QStringLiteral("key"), location.path);
    }
    return data;
}

QJsonObject CloudWebhookEvents::failedData(const UploadJob &job)
{
    QJsonObject data = fileData(job);
    data.insert(QStringLiteral("error"), job.error.text());
    return data;
}

} // namespace fourclip
