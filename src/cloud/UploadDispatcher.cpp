#include "UploadDispatcher.h"

#include "CloudClock.h"
#include "CloudDestination.h"
#include "Logging.h"
#include "UploadGate.h"
#include "UploadQueue.h"

#include <algorithm>

namespace take {

UploadDispatcher::UploadDispatcher(const Dependencies &dependencies, QObject *parent)
    : QObject(parent)
    , m_queue(dependencies.queue)
    , m_gate(dependencies.gate)
    , m_clock(dependencies.clock)
    , m_runner(dependencies.clock, dependencies.limiter, this)
{
    connect(m_gate, &UploadGate::changed, this, &UploadDispatcher::onGateChanged);
    connect(&m_runner, &UploadRunner::progressed, this, &UploadDispatcher::onProgress);
    connect(&m_runner, &UploadRunner::finished, this, &UploadDispatcher::onFinished);
}

void UploadDispatcher::addDestination(CloudDestination *destination)
{
    m_destinations.insert(destination->id(), destination);
}

void UploadDispatcher::kick()
{
    if (!m_gate->isOpen() || m_runner.isRunning())
        return;
    std::optional<UploadJob> job = m_queue->nextReady(m_clock->now());
    if (!job)
        return scheduleWakeUp();
    CloudDestination *destination = m_destinations.value(job->destinationId);
    if (!destination) {
        markFailed(*job, tr("Destino de nuvem desconhecido: %1.").arg(job->destinationId));
        return kickLater();
    }
    job->state = UploadJob::State::Uploading;
    job->error.clear();
    m_queue->update(*job);
    m_runner.start(*job, destination);
}

void UploadDispatcher::retry(const QString &jobId)
{
    std::optional<UploadJob> job = m_queue->job(jobId);
    if (!job || job->state == UploadJob::State::Uploaded || m_runner.jobId() == jobId)
        return;
    job->state = job->bytesSent > 0 ? UploadJob::State::Paused : UploadJob::State::Pending;
    job->attempts = 0;
    job->nextAttemptAt = {};
    job->error.clear();
    m_queue->update(*job);
    kick();
}

void UploadDispatcher::remove(const QString &jobId)
{
    std::optional<UploadJob> job = m_queue->job(jobId);
    if (!job)
        return;
    if (m_runner.jobId() == jobId)
        job = m_runner.stop();
    CloudDestination *destination = m_destinations.value(job->destinationId);
    if (destination && !job->resumeState.isEmpty() && job->state != UploadJob::State::Uploaded)
        destination->abort(job->resumeState, [](const CloudResult &) { });
    m_queue->remove(jobId);
    kickLater();
}

void UploadDispatcher::onGateChanged()
{
    if (m_gate->isOpen())
        kick();
    else
        pauseCurrent();
}

void UploadDispatcher::pauseCurrent()
{
    if (!m_runner.isRunning())
        return;
    UploadJob job = m_runner.stop();
    job.state = UploadJob::State::Paused;
    m_queue->update(job);
}

void UploadDispatcher::onProgress(UploadJob job)
{
    job.state = UploadJob::State::Uploading;
    m_queue->update(job);
}

void UploadDispatcher::onFinished(UploadJob job, const CloudResult &result)
{
    switch (result.status) {
    case CloudResult::Status::Ok: markUploaded(job, result.location); break;
    case CloudResult::Status::Restart:
        job.resumeState = {};
        job.bytesSent = 0;
        scheduleRetry(job, result);
        break;
    case CloudResult::Status::Retry: scheduleRetry(job, result); break;
    case CloudResult::Status::Failed: markFailed(job, result.error); break;
    case CloudResult::Status::Cancelled:
        job.state = UploadJob::State::Paused;
        m_queue->update(job);
        break;
    }
    kickLater();
}

void UploadDispatcher::markUploaded(UploadJob &job, const CloudLocation &location)
{
    job.state = UploadJob::State::Uploaded;
    job.location = location;
    job.confirmedAt = m_clock->now();
    job.bytesSent = job.size;
    job.attempts = 0;
    job.nextAttemptAt = {};
    job.error.clear();
    m_queue->update(job);
    qCInfo(lcCloud) << "Enviado:" << job.filePath << "→" << location.container << location.path;
    emit uploaded(job);
}

void UploadDispatcher::scheduleRetry(UploadJob &job, const CloudResult &result)
{
    ++job.attempts;
    if (job.attempts >= UploadJob::MaxAutomaticAttempts)
        return markFailed(job, result.error);
    job.state = job.bytesSent > 0 ? UploadJob::State::Paused : UploadJob::State::Pending;
    job.error = result.error;
    // A sessão que sumiu recomeça na hora; falha de rede espera para não insistir à toa.
    const bool waits = result.status == CloudResult::Status::Retry;
    job.nextAttemptAt = waits ? m_clock->now().addMSecs(UploadJob::retryDelayMs(job.attempts)) : QDateTime();
    m_queue->update(job);
}

void UploadDispatcher::markFailed(UploadJob &job, const QString &error)
{
    job.state = UploadJob::State::Failed;
    job.error = error;
    job.nextAttemptAt = {};
    m_queue->update(job);
    emit failed(job);
}

void UploadDispatcher::scheduleWakeUp()
{
    const QDateTime next = m_queue->nextAttemptAt();
    if (!next.isValid() || next == m_wakeUpAt)
        return;
    m_wakeUpAt = next;
    m_clock->schedule(std::max<qint64>(0, m_clock->now().msecsTo(next)), this, [this] { kick(); });
}

void UploadDispatcher::kickLater()
{
    QMetaObject::invokeMethod(this, &UploadDispatcher::kick, Qt::QueuedConnection);
}

} // namespace take
