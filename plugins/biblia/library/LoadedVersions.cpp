#include "LoadedVersions.h"

#include "BibleLogging.h"
#include "BibleStore.h"
#include "PackageReader.h"

#include <QFutureWatcher>
#include <QTimer>
#include <QtConcurrent/QtConcurrentRun>

namespace fourclip::biblia {

namespace {

using LoadResult = std::shared_ptr<const LoadedVersion>;

// Roda fora da thread da interface: só usa os argumentos (nada do store nem do QObject).
LoadResult loadPackage(const QString &id, const QString &path, const QString &sha256)
{
    const std::optional<QByteArray> bytes = BibleStore::readVerified(path, sha256);
    if (!bytes)
        return nullptr;
    std::optional<BiblePackage> package = PackageReader::read(*bytes);
    if (!package || package->version().id != id)
        return nullptr;
    auto version = std::make_shared<LoadedVersion>();
    version->search = VerseSearch(*package);
    version->package = std::move(*package);
    return version;
}

} // namespace

LoadedVersions::LoadedVersions(BibleStore *store, QObject *parent)
    : QObject(parent)
    , m_store(store)
{
    Q_ASSERT(m_store);
}

void LoadedVersions::load(const QString &id)
{
    if (m_versions.contains(id) || m_loading.contains(id))
        return;
    const quint64 ticket = ++m_nextTicket;
    m_loading.insert(id, ticket);
    const std::optional<InstalledVersion> installed = m_store->installedVersion(id);
    if (!installed) {
        QTimer::singleShot(0, this, [this, id, ticket] { finish(id, ticket, nullptr); });
        return;
    }
    auto *watcher = new QFutureWatcher<LoadResult>(this);
    connect(watcher, &QFutureWatcher<LoadResult>::finished, this, [this, watcher, id, ticket] {
        finish(id, ticket, watcher->result());
        watcher->deleteLater();
    });
    watcher->setFuture(QtConcurrent::run(loadPackage, id, m_store->packagePath(id), installed->sha256));
}

void LoadedVersions::forget(const QString &id)
{
    m_versions.remove(id);
    m_loading.remove(id);
}

void LoadedVersions::finish(const QString &id, quint64 ticket, const std::shared_ptr<const LoadedVersion> &version)
{
    if (m_loading.value(id) != ticket)
        return; // esquecida (ou recarregada) enquanto carregava
    m_loading.remove(id);
    if (!version) {
        qCWarning(lcBiblia) << "não foi possível carregar a versão" << id;
        emit failed(id);
        return;
    }
    m_versions.insert(id, version);
    emit loaded(id);
}

} // namespace fourclip::biblia
