#include "EngineOutputSync.h"

#include "Logging.h"

namespace fourclip {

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

// Nome do sender pelo número da saída ("4clip 3"): estável quando a fonte muda, e sem o nome do
// computador, que o próprio NDI acrescenta.
QString senderName(EngineOutputKind kind, int slot)
{
    if (kind == EngineOutputKind::VirtualCamera)
        return QStringLiteral("4clip");
    return QStringLiteral("4clip %1").arg(slot + 1);
}

// Como no vMix: o nome do computador e o do sender ("ESTUDIO (4clip 3)"). É uma estimativa: o
// NDI usa o nome de rede da máquina, que pode diferir do machineHostName (NdiMachineName).
QString displayNameOf(EngineOutputKind kind, int slot, const QString &localMachine)
{
    if (kind == EngineOutputKind::VirtualCamera)
        return senderName(kind, slot);
    return QStringLiteral("%1 (%2)").arg(localMachine, senderName(kind, slot));
}

QString ndiReason(RuntimeState state)
{
    switch (state) {
    case RuntimeState::Missing: return QStringLiteral("ndiMissing");
    case RuntimeState::Incomplete: return QStringLiteral("ndiIncomplete");
    default: return {};
    }
}

} // namespace

EngineOutputSync::EngineOutputSync(Engine *engine, const QString &localMachine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_localMachine(localMachine)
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
    return EngineOutputRequest{*kind, *target, senderName(*kind, slot)};
}

QString EngineOutputSync::displayName(const ExternalOutput &output, int slot) const
{
    const std::optional<EngineOutputRequest> request = requestFor(output, slot);
    return request ? displayNameOf(request->kind, slot, m_localMachine) : QString();
}

QString EngineOutputSync::unavailableReason(OutputDestination::Kind kind) const
{
    const std::optional<EngineOutputKind> engine = engineKind(kind);
    if (!engine || supports(kind))
        return {};
    const QString ndiKey = *engine == EngineOutputKind::Ndi && m_engine ? ndiReason(m_engine->ndiRuntime()) : QString();
    return ndiKey.isEmpty() ? QStringLiteral("engine") : ndiKey;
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

} // namespace fourclip
