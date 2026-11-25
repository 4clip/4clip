#include "UploadQueueModel.h"

#include "UploadQueue.h"

namespace fourclip {

namespace {

constexpr int FirstRole = UploadQueueModel::JobIdRole;
constexpr int LastRole = UploadQueueModel::WaitingRetryRole;

// No Drive o caminho é o id do arquivo, que não diz nada ao operador: só a pasta (o link abre o
// arquivo). No S3, balde/chave.
QString place(const CloudLocation &location)
{
    if (location.isEmpty())
        return {};
    if (location.provider == QLatin1String("drive"))
        return location.container;
    return location.container.isEmpty() ? location.path : location.container + QLatin1Char('/') + location.path;
}

} // namespace

UploadQueueModel::UploadQueueModel(UploadQueue *queue, QObject *parent)
    : QAbstractListModel(parent)
    , m_queue(queue)
    , m_jobs(queue->jobs())
{
    connect(queue, &UploadQueue::jobAdded, this, &UploadQueueModel::onAdded);
    connect(queue, &UploadQueue::jobChanged, this, &UploadQueueModel::onChanged);
    connect(queue, &UploadQueue::jobRemoved, this, &UploadQueueModel::onRemoved);
}

int UploadQueueModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant UploadQueueModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    return value(m_jobs.at(index.row()), role);
}

QVariant UploadQueueModel::value(const UploadJob &job, int role)
{
    switch (role) {
    case JobIdRole: return job.id;
    case FileNameRole: return job.fileName();
    case FilePathRole: return job.filePath;
    case KindRole: return UploadJob::kindName(job.kind);
    case StateRole: return UploadJob::stateName(job.state);
    case ProgressRole: return job.size > 0 ? double(job.bytesSent) / double(job.size) : 0.0;
    case SizeBytesRole: return double(job.size);
    case SentBytesRole: return double(job.bytesSent);
    case ErrorRole: return job.error.text();
    case DestinationRole: return job.destinationId;
    case LinkRole: return job.location.link;
    case PlaceRole: return place(job.location);
    case PresetRole: return job.presetName;
    case WaitingRetryRole: return !job.isFinished() && job.nextAttemptAt.isValid();
    default: return {};
    }
}

QHash<int, QByteArray> UploadQueueModel::roleNames() const
{
    return {
        {JobIdRole, "jobId"},
        {FileNameRole, "fileName"},
        {FilePathRole, "filePath"},
        {KindRole, "kind"},
        {StateRole, "uploadState"}, // "state" já existe no Item do QML
        {ProgressRole, "progress"},
        {SizeBytesRole, "sizeBytes"},
        {SentBytesRole, "sentBytes"},
        {ErrorRole, "error"},
        {DestinationRole, "destination"},
        {LinkRole, "link"},
        {PlaceRole, "place"},
        {PresetRole, "presetName"},
        {WaitingRetryRole, "waitingRetry"},
    };
}

QList<int> UploadQueueModel::changedRoles(const UploadJob &before, const UploadJob &after)
{
    QList<int> roles;
    for (int role = FirstRole; role <= LastRole; ++role) {
        if (value(before, role) != value(after, role))
            roles.append(role);
    }
    return roles;
}

void UploadQueueModel::retranslate()
{
    if (!m_jobs.isEmpty())
        emit dataChanged(index(0), index(count() - 1), {ErrorRole});
}

void UploadQueueModel::onAdded(qsizetype row)
{
    beginInsertRows({}, int(row), int(row));
    m_jobs.insert(row, m_queue->jobs().at(row));
    endInsertRows();
    emit countChanged();
}

void UploadQueueModel::onChanged(qsizetype row)
{
    const UploadJob &after = m_queue->jobs().at(row);
    const QList<int> roles = changedRoles(m_jobs.at(row), after);
    m_jobs[row] = after;
    if (!roles.isEmpty())
        emit dataChanged(index(int(row)), index(int(row)), roles);
}

void UploadQueueModel::onRemoved(qsizetype row)
{
    beginRemoveRows({}, int(row), int(row));
    m_jobs.removeAt(row);
    endRemoveRows();
    emit countChanged();
}

} // namespace fourclip
