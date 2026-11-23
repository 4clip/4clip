#include "NdiDiscoveryController.h"

#include "Logging.h"
#include "NdiSourceModel.h"
#include "NdiSourceName.h"

namespace take {

NdiDiscoveryController::NdiDiscoveryController(Engine *engine, QObject *parent, const QString &localMachine)
    : QObject(parent)
    , m_engine(engine)
    , m_sources(new NdiSourceModel(this))
    , m_localMachine(localMachine)
{
    Q_ASSERT(engine);
    connect(engine, &Engine::ndiSourcesChanged, this, &NdiDiscoveryController::onSources);
}

// A descoberta não fica ligada no motor depois que a tela some (o App é destruído antes dele).
NdiDiscoveryController::~NdiDiscoveryController()
{
    if (m_active && m_engine)
        m_engine->setNdiDiscovery(false);
}

void NdiDiscoveryController::setActive(bool active)
{
    if (m_active == active || (active && !runtimeReady()))
        return;
    m_active = active;
    if (!active)
        m_sources->clear();
    qCDebug(lcSwitcher) << "Procura de fontes NDI" << (active ? "ligada" : "desligada");
    if (m_engine)
        m_engine->setNdiDiscovery(active);
    emit activeChanged();
}

void NdiDiscoveryController::searchAgain()
{
    if (!m_active || !m_engine)
        return;
    m_sources->clear();
    m_engine->setNdiDiscovery(false);
    m_engine->setNdiDiscovery(true);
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
        rows.append({info, NdiSourceName::isTakeOutput(info.name, m_localMachine)});
    m_sources->setRows(rows);
}

} // namespace take
