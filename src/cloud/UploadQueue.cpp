#include "UploadQueue.h"

#include <algorithm>
#include <utility>

namespace fourclip {

UploadQueue::UploadQueue(UploadQueueStore store, QObject *parent)
    : QObject(parent)
    , m_store(std::move(store))
{ }

void UploadQueue::load()
{
    m_jobs = m_store.load();
    for (UploadJob &job : m_jobs) {
        if (job.state == UploadJob::State::Uploading)
            job.state = UploadJob::State::Paused;
    }
}

qsizetype UploadQueue::indexOf(const QString &id) const
{
    const auto it = std::find_if(m_jobs.cbegin(), m_jobs.cend(), [&](const UploadJob &job) { return job.id == id; });
    return it == m_jobs.cend() ? -1 : it - m_jobs.cbegin();
}

std::optional<UploadJob> UploadQueue::job(const QString &id) const
{
    const qsizetype row = indexOf(id);
    return row < 0 ? std::nullopt : std::optional<UploadJob>(m_jobs.at(row));
}

bool UploadQueue::add(const UploadJob &job)
{
    const bool queued = std::any_of(m_jobs.cbegin(), m_jobs.cend(), [&](const UploadJob &existing) {
        return existing.filePath == job.filePath && existing.destinationId == job.destinationId
            && existing.state != UploadJob::State::Failed;
    });
    if (queued || job.id.isEmpty() || indexOf(job.id) >= 0)
        return false;
    m_jobs.append(job);
    save();
    emit jobAdded(m_jobs.size() - 1);
    return true;
}

void UploadQueue::update(const UploadJob &job)
{
    const qsizetype row = indexOf(job.id);
    if (row < 0)
        return;
    m_jobs[row] = job;
    save();
    emit jobChanged(row);
}

void UploadQueue::remove(const QString &id)
{
    const qsizetype row = indexOf(id);
    if (row < 0)
        return;
    m_jobs.removeAt(row);
    save();
    emit jobRemoved(row);
}

std::optional<UploadJob> UploadQueue::nextReady(const QDateTime &now,
                                                const std::function<bool(const UploadJob &)> &accepts) const
{
    // Quem já começou (pausado) vai primeiro: termina o que tem partes no provedor.
    for (const UploadJob::State state : {UploadJob::State::Paused, UploadJob::State::Pending}) {
        for (const UploadJob &job : m_jobs) {
            if (job.state == state && job.isReady(now) && (!accepts || accepts(job)))
                return job;
        }
    }
    return std::nullopt;
}

QDateTime UploadQueue::nextAttemptAt() const
{
    QDateTime earliest;
    for (const UploadJob &job : m_jobs) {
        const bool waiting = (job.state == UploadJob::State::Pending || job.state == UploadJob::State::Paused)
            && job.nextAttemptAt.isValid();
        if (waiting && (!earliest.isValid() || job.nextAttemptAt < earliest))
            earliest = job.nextAttemptAt;
    }
    return earliest;
}

void UploadQueue::save() const
{
    m_store.save(m_jobs);
}

} // namespace fourclip
