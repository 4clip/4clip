#include "MediaPackController.h"

#include "Logging.h"
#include "MediaPackJob.h"
#include "PresetsController.h"

#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QStorageInfo>

#include <cmath>
#include <utility>

namespace fourclip {

namespace {

// "2,4 GB", "186 GB": uma casa decimal só abaixo de 10.
QString sizeLabel(qint64 bytes)
{
    constexpr double Base = 1000.0;
    const int unit = bytes < Base ? 0 : int(std::log(double(bytes)) / std::log(Base));
    const int precision = bytes / std::pow(Base, unit) < 10.0 && unit > 0 ? 1 : 0;
    return QLocale().formattedDataSize(bytes, precision, QLocale::DataSizeSIFormat);
}

} // namespace

MediaPackController::MediaPackController(Parts parts, QObject *parent)
    : QObject(parent)
    , m_presets(parts.presets)
    , m_snapshot(std::move(parts.snapshot))
    , m_freeBytes(parts.freeBytes ? std::move(parts.freeBytes) : FreeSpace(&MediaPackController::storageFreeBytes))
{
    Q_ASSERT(m_presets && m_snapshot);
}

MediaPackController::~MediaPackController()
{
    delete m_job; // cancela e espera a thread
}

QVariantMap MediaPackController::info(const QString &presetPath) const
{
    const MediaPackPlan plan = MediaPackPlan::make(m_snapshot(), presetPath);
    const qint64 free = m_freeBytes(plan.folder);
    return {{QStringLiteral("files"), int(plan.files.size())},
            {QStringLiteral("missing"), int(plan.missing.size())},
            {QStringLiteral("size"), sizeLabel(plan.totalBytes())},
            {QStringLiteral("free"), sizeLabel(free)},
            {QStringLiteral("enoughSpace"), plan.bytesToCopy() <= free},
            {QStringLiteral("folderName"), QFileInfo(plan.folder).fileName()}};
}

bool MediaPackController::saveAs(const QString &path, const QString &name, const QString &description,
                                 const QStringList &parts)
{
    if (busy())
        return false;
    const MediaPackPlan plan = MediaPackPlan::make(m_snapshot(), path);
    const qint64 free = m_freeBytes(plan.folder);
    if (plan.bytesToCopy() > free) {
        emit failed(tr("Não há espaço para empacotar as mídias: faltam %1 no disco de destino.")
                        .arg(sizeLabel(plan.bytesToCopy() - free)));
        return false;
    }
    m_target = {path, name, description, PresetParts::fromNames(parts)};
    start(plan);
    return true;
}

void MediaPackController::start(const MediaPackPlan &plan)
{
    m_job = new MediaPackJob(plan, this);
    connect(m_job, &MediaPackJob::progressed, this,
            [this](qint64 copied, qint64 total) { setProgress(total > 0 ? double(copied) / double(total) : 1.0); });
    connect(m_job, &MediaPackJob::finished, this,
            [this, targets = plan.targets()](MediaCopier::Result result, const QString &error) {
                onFinished(result, error, targets);
            });
    setProgress(0.0);
    emit busyChanged();
    qCInfo(lcSwitcher) << "Empacotando" << plan.files.size() << "mídias em" << plan.folder;
    m_job->start();
}

void MediaPackController::cancel()
{
    if (m_job)
        m_job->cancel();
}

qint64 MediaPackController::storageFreeBytes(const QString &folder)
{
    // A pasta das mídias ainda pode não existir: mede o disco da primeira pasta que existe.
    QDir dir(folder);
    while (!dir.exists() && dir.cdUp()) {
    }
    return QStorageInfo(dir.absolutePath()).bytesAvailable();
}

void MediaPackController::setProgress(double progress)
{
    if (qFuzzyCompare(1.0 + m_progress, 1.0 + progress))
        return;
    m_progress = progress;
    emit progressChanged();
}

void MediaPackController::onFinished(MediaCopier::Result result, const QString &error,
                                     const QHash<QString, QString> &targets)
{
    m_job->deleteLater();
    m_job = nullptr;
    emit busyChanged();
    if (result == MediaCopier::Result::Failed)
        emit failed(error);
    const bool saved = result == MediaCopier::Result::Done
        && m_presets->saveAsPacked(m_target, targets);
    emit finished(saved);
}

} // namespace fourclip
