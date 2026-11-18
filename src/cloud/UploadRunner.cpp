#include "UploadRunner.h"

#include "BandwidthLimiter.h"
#include "CloudClock.h"
#include "Logging.h"

#include <QFileInfo>
#include <QPointer>

#include <algorithm>
#include <utility>

namespace take {

UploadRunner::UploadRunner(CloudClock *clock, BandwidthLimiter *limiter, QObject *parent)
    : QObject(parent)
    , m_clock(clock)
    , m_limiter(limiter)
    , m_reader(this)
{ }

void UploadRunner::start(const UploadJob &job, CloudDestination *destination)
{
    stop();
    m_job = job;
    m_destination = destination;
    m_running = true;
    ++m_generation;
    qCInfo(lcCloud) << "Enviando" << job.filePath << "para" << job.destinationId << "a partir de" << job.bytesSent;
    if (checkFile())
        open();
}

UploadJob UploadRunner::stop()
{
    if (!m_running)
        return m_job;
    ++m_generation;
    m_running = false;
    m_reader.cancel();
    m_destination->cancel();
    qCInfo(lcCloud) << "Envio pausado:" << m_job.filePath << m_job.bytesSent << "bytes confirmados";
    return m_job;
}

bool UploadRunner::checkFile()
{
    const QFileInfo file(m_job.filePath);
    if (!file.exists()) {
        end(CloudResult::failure(CloudResult::Status::Failed, tr("O arquivo %1 não existe mais.").arg(m_job.filePath)));
        return false;
    }
    if (file.size() == m_job.size)
        return true;
    if (!m_job.resumeState.isEmpty()) {
        end(CloudResult::failure(CloudResult::Status::Failed, tr("O arquivo %1 mudou depois de entrar na fila.").arg(m_job.filePath)));
        return false;
    }
    m_job.size = file.size();
    return true;
}

void UploadRunner::open()
{
    auto next = guarded([this](const CloudResult &result) {
        accept(result);
        sendNext();
    });
    if (m_job.resumeState.isEmpty())
        m_destination->begin(m_job.source(), std::move(next));
    else
        m_destination->resume(m_job.source(), m_job.resumeState, std::move(next));
}

void UploadRunner::accept(const CloudResult &result)
{
    m_job.resumeState = result.state;
    m_job.bytesSent = result.confirmedBytes;
    emit progressed(m_job);
}

void UploadRunner::sendNext()
{
    if (m_job.bytesSent >= m_job.size)
        return complete();
    readChunk(std::min(m_destination->chunkSize(m_job.size), m_job.size - m_job.bytesSent));
}

void UploadRunner::readChunk(qint64 length)
{
    const quint64 generation = m_generation;
    m_reader.read(m_job.filePath, m_job.bytesSent, length, [this, generation](const FileChunkReader::Result &read) {
        if (generation != m_generation)
            return;
        if (!read.error.isEmpty())
            return end(CloudResult::failure(CloudResult::Status::Failed, read.error));
        const qint64 waitMs = m_limiter->reserve(read.chunk.data.size());
        if (waitMs <= 0)
            return sendChunk(read.chunk);
        m_clock->schedule(waitMs, this, [this, generation, chunk = read.chunk] {
            if (generation == m_generation)
                sendChunk(chunk);
        });
    });
}

void UploadRunner::sendChunk(const UploadChunk &chunk)
{
    m_destination->sendChunk(m_job.resumeState, chunk, guarded([this](const CloudResult &result) {
        accept(result);
        sendNext();
    }));
}

void UploadRunner::complete()
{
    m_destination->finish(m_job.source(), m_job.resumeState, guarded([this](const CloudResult &result) {
        m_job.location = result.location;
        end(result);
    }));
}

void UploadRunner::end(const CloudResult &result)
{
    m_running = false;
    ++m_generation;
    if (!result.ok())
        qCWarning(lcCloud) << "Envio de" << m_job.filePath << "parou:" << result.error;
    emit finished(m_job, result);
}

CloudDestination::Done UploadRunner::guarded(std::function<void(const CloudResult &)> next)
{
    // QPointer: o provedor pode responder depois de este objeto sumir.
    return [self = QPointer<UploadRunner>(this), generation = m_generation, next = std::move(next)](const CloudResult &result) {
        if (!self || generation != self->m_generation)
            return;
        if (!result.ok())
            return self->end(result);
        next(result);
    };
}

} // namespace take
