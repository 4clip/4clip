#include "NdiDiscoveryController.h"

#include "Logging.h"
#include "NdiSourceModel.h"
#include "NdiSourceName.h"

namespace fourclip {

NdiDiscoveryController::NdiDiscoveryController(Engine *engine, const QString &localMachine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_sources(new NdiSourceModel(this))
    , m_localMachine(localMachine)
{
    Q_ASSERT(engine);
    connect(engine, &Engine::ndiSourcesChanged, this, &NdiDiscoveryController::onSources);
    m_settle.setSingleShot(true);
    m_settle.setInterval(SettleMs);
    connect(&m_settle, &QTimer::timeout, this, [this] { setSearched(true); });
}

// A descoberta não fica ligada no motor depois que a tela some (o App é destruído antes dele).
NdiDiscoveryController::~NdiDiscoveryController()
{
    if (m_active && m_engine)
        m_engine->setNdiDiscovery(false);
}

void NdiDiscoveryController::watch()
{
    if (!runtimeReady())
        return;
    if (++m_watchers == 1)
        start();
}

void NdiDiscoveryController::unwatch()
{
    if (m_watchers == 0)
        return;
    if (--m_watchers == 0)
        stop();
}

void NdiDiscoveryController::searchAgain()
{
    if (!m_active || !m_engine)
        return;
    m_sources->clear();
    setSearched(false);
    m_engine->setNdiDiscovery(false);
    m_engine->setNdiDiscovery(true);
    m_settle.start();
}

void NdiDiscoveryController::start()
{
    m_active = true;
    qCDebug(lcSwitcher) << "Procura de fontes NDI ligada";
    if (m_engine)
        m_engine->setNdiDiscovery(true);
    m_settle.start();
    emit activeChanged();
}

void NdiDiscoveryController::stop()
{
    m_active = false;
    m_settle.stop();
    setSearched(false);
    m_sources->clear();
    qCDebug(lcSwitcher) << "Procura de fontes NDI desligada";
    if (m_engine)
        m_engine->setNdiDiscovery(false);
    emit activeChanged();
}

void NdiDiscoveryController::setSearched(bool searched)
{
    if (m_searched == searched)
        return;
    m_searched = searched;
    emit searchedChanged();
}

bool NdiDiscoveryController::runtimeReady() const
{
    return m_engine && m_engine->ndiRuntime() == RuntimeState::Ready;
}

void NdiDiscoveryController::onSources(const QList<NdiSourceInfo> &sources)
{
    if (!m_active)
        return; // resposta atrasada de uma procura que já foi desligada
    QList<NdiSourceRow> rows;
    rows.reserve(sources.size());
    for (const NdiSourceInfo &info : sources)
        rows.append({info, NdiSourceName::isFourclipOutput(info.name, m_localMachine)});
    m_sources->setRows(rows);
}

} // namespace fourclip
