#include "LocalCleanup.h"

#include "Logging.h"
#include "UploadQueue.h"

#include <QFile>
#include <QFileInfo>

namespace fourclip {

namespace {

bool isDue(const UploadJob &job, const LocalCleanup::Rule &rule, const QDateTime &now)
{
    return job.state == UploadJob::State::Uploaded && !job.localDeleted && job.confirmedAt.isValid()
        && job.confirmedAt.addDays(rule.days) <= now;
}

} // namespace

LocalCleanup::LocalCleanup(UploadQueue *queue)
    : m_queue(queue)
{ }

int LocalCleanup::run(const Rule &rule, const QDateTime &now)
{
    if (!rule.enabled || rule.days < 1)
        return 0;
    int removed = 0;
    const QList<UploadJob> jobs = m_queue->jobs();
    for (UploadJob job : jobs) {
        if (!isDue(job, rule, now))
            continue;
        const QFileInfo file(job.filePath);
        const bool exists = file.exists();
        if (exists && file.size() != job.size)
            continue;
        if (exists && !QFile::remove(job.filePath)) {
            qCWarning(lcCloud) << "Não foi possível apagar a cópia local" << job.filePath;
            continue;
        }
        removed += exists ? 1 : 0;
        job.localDeleted = true;
        m_queue->update(job);
        qCInfo(lcCloud) << "Cópia local apagada (confirmada na nuvem):" << job.filePath;
    }
    return removed;
}

} // namespace fourclip
