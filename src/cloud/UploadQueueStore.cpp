#include "UploadQueueStore.h"

#include "Logging.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>

#include <utility>

namespace fourclip {

namespace {

constexpr int FileVersion = 1;
const QString VersionKey = QStringLiteral("version");
const QString JobsKey = QStringLiteral("jobs");

} // namespace

UploadQueueStore::UploadQueueStore(QString filePath)
    : m_filePath(std::move(filePath))
{ }

QList<UploadJob> UploadQueueStore::load() const
{
    QFile file(m_filePath);
    if (m_filePath.isEmpty() || !file.open(QIODevice::ReadOnly))
        return {};
    QList<UploadJob> jobs;
    const QJsonArray list = QJsonDocument::fromJson(file.readAll()).object().value(JobsKey).toArray();
    for (const QJsonValue &value : list) {
        if (const auto job = UploadJob::fromJson(value.toObject()))
            jobs.append(*job);
    }
    return jobs;
}

bool UploadQueueStore::save(const QList<UploadJob> &jobs) const
{
    if (m_filePath.isEmpty())
        return true;
    QJsonArray list;
    for (const UploadJob &job : jobs)
        list.append(job.toJson());
    QDir().mkpath(QFileInfo(m_filePath).absolutePath());
    QSaveFile file(m_filePath);
    const QJsonObject root {{VersionKey, FileVersion}, {JobsKey, list}};
    const bool ok = file.open(QIODevice::WriteOnly)
        && file.write(QJsonDocument(root).toJson(QJsonDocument::Compact)) >= 0 && file.commit();
    if (!ok)
        qCWarning(lcCloud) << "Não foi possível gravar a fila de envio em" << m_filePath;
    return ok;
}

} // namespace fourclip
