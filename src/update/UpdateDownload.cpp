#include "UpdateDownload.h"

#include "Logging.h"
#include "UpdateNetwork.h"

#include <QDir>
#include <QFile>

namespace fourclip {

namespace {

const QLatin1StringView PartSuffix {".part"};

} // namespace

UpdateDownload::UpdateDownload(UpdateNetwork &network, const UpdatePackage &package, const QString &folder,
                               QObject *parent)
    : QObject(parent)
    , m_network(network)
    , m_package(package)
    , m_folder(folder)
{
}

UpdateDownload::~UpdateDownload()
{
    cancel();
}

void UpdateDownload::start()
{
    QDir().mkpath(m_folder);
    QFile::remove(filePath());
    m_transfer = m_network.download(m_package.url, partPath(), m_package.size, this);
    connect(m_transfer, &UpdateTransfer::progress, this,
            [this](qint64 received) { emit progress(received, m_package.size); });
    connect(m_transfer, &UpdateTransfer::finished, this, &UpdateDownload::complete);
}

void UpdateDownload::cancel()
{
    if (!m_transfer)
        return;
    m_transfer->abort(); // fecha o arquivo antes de apagar (Windows)
    m_transfer->deleteLater();
    m_transfer = nullptr;
    discard();
}

QString UpdateDownload::filePath() const
{
    return QDir(m_folder).filePath(m_package.name);
}

qint64 UpdateDownload::received() const
{
    return m_transfer ? m_transfer->received() : 0;
}

void UpdateDownload::clearFolder(const QString &folder)
{
    QDir dir(folder);
    for (const QString &name : dir.entryList(QDir::Files | QDir::Hidden))
        dir.remove(name);
}

QString UpdateDownload::partPath() const
{
    return filePath() + PartSuffix;
}

void UpdateDownload::complete()
{
    const bool failed = m_transfer->failed();
    const bool matches = !failed && matchesFeed();
    m_transfer->deleteLater(); // é quem está emitindo
    m_transfer = nullptr;
    if (failed || !matches) {
        discard();
        emit finished(failed ? Outcome::Offline : Outcome::Corrupt);
        return;
    }
    if (!QFile::rename(partPath(), filePath())) {
        discard();
        emit finished(Outcome::Corrupt);
        return;
    }
    emit finished(Outcome::Ready);
}

bool UpdateDownload::matchesFeed() const
{
    const bool matches = m_transfer->received() == m_package.size && m_transfer->sha256() == m_package.sha256;
    if (!matches)
        qCWarning(lcUpdates) << "Pacote baixado não confere com o feed:" << m_package.name << m_transfer->received();
    return matches;
}

void UpdateDownload::discard()
{
    QFile::remove(partPath());
}

} // namespace fourclip
