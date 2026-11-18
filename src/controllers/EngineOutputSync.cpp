#include "EngineOutputSync.h"

#include "Logging.h"

#include <QSysInfo>

namespace take {

namespace {

std::optional<EngineOutputKind> engineKind(OutputDestination::Kind kind)
{
    switch (kind) {
    case OutputDestination::Kind::Ndi: return EngineOutputKind::Ndi;
    case OutputDestination::Kind::Sdi: return EngineOutputKind::Sdi;
    case OutputDestination::Kind::VirtualCamera: return EngineOutputKind::VirtualCamera;
    default: return std::nullopt;
    }
}

// Multiview e tela preta não têm alvo no motor: nunca viram Program por engano.
std::optional<DisplayTarget> displayTarget(const OutputSource &source)
{
    switch (source.kind) {
    case OutputSource::Kind::Program: return DisplayTarget{DisplayTarget::Kind::Program, NoInput};
    case OutputSource::Kind::Preview: return DisplayTarget{DisplayTarget::Kind::Preview, NoInput};
    case OutputSource::Kind::Input: return DisplayTarget{DisplayTarget::Kind::Input, source.input};
    case OutputSource::Kind::Multiview:
    case OutputSource::Kind::None: return std::nullopt;
    }
    return std::nullopt;
}

// Como no vMix: o nome do computador e o número da saída ("ESTUDIO (Take 3)").
QString networkName(EngineOutputKind kind, int slot)
{
    if (kind == EngineOutputKind::VirtualCamera)
        return QStringLiteral("Take");
    const QString host = QSysInfo::machineHostName().section(QLatin1Char('.'), 0, 0).toUpper();
    return QStringLiteral("%1 (Take %2)").arg(host).arg(slot + 1);
}

} // namespace

EngineOutputSync::EngineOutputSync(Engine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
    Q_ASSERT(engine);
    connect(engine, &Engine::engineOutputStateChanged, this, &EngineOutputSync::onEngineState);
}

bool EngineOutputSync::supports(OutputDestination::Kind kind) const
{
    const std::optional<EngineOutputKind> engine = engineKind(kind);
    return engine && m_engine && m_engine->supportsEngineOutput(*engine);
}

std::optional<EngineOutputRequest> EngineOutputSync::requestFor(const ExternalOutput &output, int slot)
{
    const std::optional<EngineOutputKind> kind = engineKind(output.destination.kind);
    const std::optional<DisplayTarget> target = displayTarget(output.source);
    if (!kind || !target)
        return std::nullopt;
    return EngineOutputRequest{*kind, *target, networkName(*kind, slot)};
}

void EngineOutputSync::apply(const Requests &requests)
{
    for (int slot = 0; slot < ExternalOutputCount; ++slot) {
        if (requests[slot] == m_requested[slot])
            continue;
        m_requested[slot] = requests[slot];
        m_states[slot] = requests[slot] ? State::Starting : State::Idle;
        qCInfo(lcOutput) << "Saída externa" << slot + 1 << (requests[slot] ? "pedida ao motor" : "parada");
        if (requests[slot])
            m_engine->startEngineOutput(slot, *requests[slot]);
        else
            m_engine->stopEngineOutput(slot);
    }
}

// Confirmação que chega sem pedido (parada que já foi pedida) não muda nada.
void EngineOutputSync::onEngineState(int slot, bool active)
{
    if (slot < 0 || slot >= ExternalOutputCount || !m_requested[slot])
        return;
    const State state = active ? State::Live : State::Failed;
    if (m_states[slot] == state)
        return;
    m_states[slot] = state;
    emit stateChanged();
}

} // namespace take
