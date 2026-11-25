#include "VersionDownloads.h"

#include "BibleClient.h"
#include "BibleLogging.h"
#include "BibleStore.h"
#include "LoadedVersions.h"

#include <algorithm>

namespace fourclip::biblia {

VersionDownloads::VersionDownloads(BibleClient *client, BibleStore *store, LoadedVersions *loaded, QObject *parent)
    : QObject(parent)
    , m_client(client)
    , m_store(store)
    , m_loaded(loaded)
{
    Q_ASSERT(m_client && m_store && m_loaded);
}

QList<VersionInfo> VersionDownloads::versions() const
{
    QList<VersionInfo> list = m_store->catalog();
    for (const InstalledVersion &installed : m_store->installed()) {
        const bool listed = std::any_of(list.cbegin(), list.cend(),
            [&installed](const VersionInfo &info) { return info.id == installed.info.id; });
        if (!listed)
            list.append(installed.info);
    }
    return list;
}

VersionDownloads::State VersionDownloads::state(const QString &id) const
{
    if (m_downloading.contains(id))
        return State::Downloading;
    if (const std::optional<InstalledVersion> installed = m_store->installedVersion(id)) {
        const QString listed = listedChecksum(id);
        return !listed.isEmpty() && listed != installed->info.checksum ? State::UpdateAvailable : State::Installed;
    }
    return lastError(id) == BibleError::None ? State::Available : State::Failed;
}

void VersionDownloads::refreshCatalog()
{
    if (m_refreshing)
        return;
    m_refreshing = true;
    m_client->versions(this, [this](const BibleResult<QList<VersionInfo>> &result) {
        m_refreshing = false;
        m_catalogOffline = !result.ok() || !m_store->saveCatalog(result.value);
        emit changed();
    });
}

void VersionDownloads::download(const QString &id)
{
    if (m_downloading.contains(id))
        return;
    m_downloading.insert(id);
    m_errors.remove(id);
    const std::optional<InstalledVersion> installed = m_store->installedVersion(id);
    const QString known = installed && m_store->packageBytes(id) ? installed->info.checksum : QString();
    emit changed();
    m_client->package(id, known, this, [this, id](const BibleResult<std::optional<DownloadedPackage>> &result) {
        finishDownload(id, result);
    });
}

bool VersionDownloads::remove(const QString &id)
{
    if (m_downloading.contains(id) || !m_store->remove(id))
        return false;
    m_loaded->forget(id);
    m_errors.remove(id);
    emit changed();
    return true;
}

void VersionDownloads::finishDownload(const QString &id, const BibleResult<std::optional<DownloadedPackage>> &result)
{
    m_downloading.remove(id);
    if (!result.ok()) {
        m_errors.insert(id, result.error);
    } else if (result.value && !m_store->install(*result.value, listedChecksum(id))) {
        m_errors.insert(id, BibleError::Storage);
    } else if (result.value) {
        qCInfo(lcBiblia) << "versão baixada:" << id;
        m_loaded->forget(id);
        m_loaded->load(id);
    }
    emit changed();
}

QString VersionDownloads::listedChecksum(const QString &id) const
{
    for (const VersionInfo &info : m_store->catalog()) {
        if (info.id == id)
            return info.checksum;
    }
    return {};
}

} // namespace fourclip::biblia
