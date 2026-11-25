#include "VersionsPanel.h"

#include "BibleStore.h"
#include "ErrorTexts.h"
#include "PluginHost.h"
#include "ReadingHub.h"
#include "VersionDownloads.h"

#include <QLocale>

namespace fourclip::biblia {

namespace {

constexpr double BytesPerMegabyte = 1024.0 * 1024.0;

QString stateName(VersionDownloads::State state)
{
    switch (state) {
    case VersionDownloads::State::Downloading: return QStringLiteral("downloading");
    case VersionDownloads::State::Installed: return QStringLiteral("installed");
    case VersionDownloads::State::UpdateAvailable: return QStringLiteral("update");
    case VersionDownloads::State::Failed: return QStringLiteral("failed");
    case VersionDownloads::State::Available: break;
    }
    return QStringLiteral("available");
}

QVariantList installedOf(const BibleStore &store)
{
    QVariantList list;
    for (const InstalledVersion &version : store.installed()) {
        list.append(QVariantMap{{QStringLiteral("id"), version.info.id},
                                {QStringLiteral("name"), version.info.name},
                                {QStringLiteral("abbreviation"), version.info.abbreviation}});
    }
    return list;
}

} // namespace

VersionsPanel::VersionsPanel(VersionDownloads *downloads, const BibleStore *store, plugin::PluginHost *host,
    const ReadingHub *hub, QObject *parent)
    : QObject(parent)
    , m_downloads(downloads)
    , m_store(store)
    , m_host(host)
    , m_hub(hub)
    , m_versions(new VersionListModel(this))
{
    Q_ASSERT(downloads && store && host && hub);
    connect(downloads, &VersionDownloads::changed, this, &VersionsPanel::rebuild);
    connect(&m_onAir, &QTimer::timeout, this, &VersionsPanel::checkOnAir);
    m_onAir.start(OnAirCheckMs);
    checkOnAir();
    rebuild();
}

bool VersionsPanel::download(const QString &id)
{
    checkOnAir();
    if (m_updateBlocked && m_store->installedVersion(id))
        return false;
    m_downloads->download(id);
    return true;
}

bool VersionsPanel::remove(const QString &id)
{
    checkOnAir();
    if (id == m_removeBlocked)
        return false;
    return m_downloads->remove(id);
}

void VersionsPanel::refresh()
{
    m_downloads->refreshCatalog();
}

// Linhas, baixadas e espaço usado; o QML só é avisado do que mudou de fato.
void VersionsPanel::rebuild()
{
    m_versions->setRows(rows());
    const QVariantList installed = installedOf(*m_store);
    const QString usage = sizeText(m_store->diskUsageBytes());
    const bool offline = m_downloads->catalogOffline();
    if (installed == m_installed && usage == m_diskUsage && offline == m_catalogOffline)
        return;
    m_installed = installed;
    m_diskUsage = usage;
    m_catalogOffline = offline;
    emit changed();
}

void VersionsPanel::checkOnAir()
{
    const bool blocked = !m_host->inputsOnAir().isEmpty();
    const QString reading = blocked ? m_hub->reading().passage().version : QString();
    if (blocked == m_updateBlocked && reading == m_removeBlocked)
        return;
    m_updateBlocked = blocked;
    m_removeBlocked = reading;
    emit changed();
}

QList<VersionListModel::Row> VersionsPanel::rows() const
{
    QList<VersionListModel::Row> list;
    for (const VersionInfo &info : m_downloads->versions()) {
        const std::optional<InstalledVersion> installed = m_store->installedVersion(info.id);
        list.append({info.id, info.name, info.abbreviation, info.revision, info.partial,
                     stateName(m_downloads->state(info.id)), installed ? sizeText(installed->bytes) : QString(),
                     ErrorTexts::of(m_downloads->lastError(info.id))});
    }
    return list;
}

QString VersionsPanel::sizeText(qint64 bytes) const
{
    return tr("%1 MB").arg(QLocale().toString(double(bytes) / BytesPerMegabyte, 'f', 1));
}

} // namespace fourclip::biblia
