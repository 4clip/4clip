#include "SimulatedSignals.h"

#include "ListenerPortProbe.h"
#include "StreamUrl.h"

#include <QTimer>

namespace fourclip {

namespace {

constexpr int ConnectMs = 1200;
constexpr int ListenerWaitMs = 4000;
constexpr int DroppingConnectMs = 300; // ".invalid": conecta e cai logo (capturas da tela)
constexpr int DropAfterMs = 700;

ListenerPortProbe::State portState(const StreamSource &source)
{
    const int port = StreamUrl::listenerPort(source);
    return port > 0 ? ListenerPortProbe::check(StreamUrl::listenerHost(source), port) : ListenerPortProbe::State::Free;
}

} // namespace

void SimulatedSignals::track(int id, const Input &input)
{
    if (input.kind != InputKind::Stream) {
        forget(id);
        return;
    }
    ++m_generation[id];
    m_reported.remove(id); // fonte nova: o primeiro estado sempre é avisado (como no ObsEngine)
    const StreamSource source = StreamSource::fromSettings(input.settings);
    if (portState(source) != ListenerPortProbe::State::Free)
        waitForPort(id, source);
    else
        connectTo(id, source);
}

void SimulatedSignals::connectTo(int id, const StreamSource &source)
{
    const bool listener = StreamUrl::listenerPort(source) > 0;
    const bool drops = StreamUrl::hostOf(source.url).endsWith(QLatin1String(".invalid"));
    const int liveAfterMs = drops ? DroppingConnectMs : listener ? ListenerWaitMs : ConnectMs;
    schedule(id, 0, InputSignal::Connecting);
    schedule(id, liveAfterMs, InputSignal::Live);
    if (drops)
        schedule(id, liveAfterMs + DropAfterMs, InputSignal::Lost);
}

// Mesmo contrato do ObsEngine: Connecting e, se a porta continuar ocupada na conferência
// seguinte, PortInUse ou AddressMissing (ver ListenerPortProbe).
void SimulatedSignals::waitForPort(int id, const StreamSource &source)
{
    schedule(id, 0, InputSignal::Connecting);
    checkPortLater(id, source);
}

void SimulatedSignals::checkPortLater(int id, const StreamSource &source)
{
    const int generation = m_generation.value(id);
    QTimer::singleShot(ListenerPortProbe::RetryMs, this, [this, id, generation, source] {
        if (!isCurrent(id, generation))
            return;
        const ListenerPortProbe::State state = portState(source);
        if (state == ListenerPortProbe::State::Free) {
            connectTo(id, source);
            return;
        }
        report(id, ListenerPortProbe::signalOf(state));
        checkPortLater(id, source);
    });
}

void SimulatedSignals::forget(int id)
{
    m_generation.remove(id);
    m_reported.remove(id);
}

// Só avisa quando muda (contrato do Engine::inputSignalChanged).
void SimulatedSignals::report(int id, InputSignal::Value signal)
{
    if (m_reported.value(id, InputSignal::None) == signal)
        return;
    m_reported.insert(id, signal);
    emit changed(id, int(signal));
}

void SimulatedSignals::schedule(int id, int delayMs, InputSignal::Value signal)
{
    const int generation = m_generation.value(id);
    QTimer::singleShot(delayMs, this, [this, id, generation, signal] {
        if (isCurrent(id, generation))
            report(id, signal);
    });
}

bool SimulatedSignals::isCurrent(int id, int generation) const
{
    return m_generation.contains(id) && m_generation.value(id) == generation;
}

} // namespace fourclip
