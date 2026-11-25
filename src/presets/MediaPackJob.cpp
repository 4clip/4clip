#include "MediaPackJob.h"

#include <utility>

namespace fourclip {

MediaPackJob::MediaPackJob(MediaPackPlan plan, QObject *parent)
    : QObject(parent)
    , m_plan(std::move(plan))
{
}

MediaPackJob::~MediaPackJob()
{
    if (!m_thread)
        return;
    cancel();
    m_thread->wait();
    delete m_thread;
}

void MediaPackJob::start()
{
    if (m_thread)
        return;
    m_thread = QThread::create([this] { run(); });
    // O resultado é lido na thread deste objeto, depois que a cópia terminou de vez.
    connect(m_thread, &QThread::finished, this, [this] { emit finished(m_result, m_error); });
    m_thread->start();
}

void MediaPackJob::run()
{
    m_result = MediaCopier::copy(
        m_plan,
        [this](qint64 copied, qint64 total) {
            emit progressed(copied, total);
            return !m_cancel.load();
        },
        &m_error);
}

} // namespace fourclip
