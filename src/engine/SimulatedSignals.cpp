#include "SimulatedSignals.h"

#include "StreamSource.h"
#include "StreamUrl.h"

#include <QTimer>

namespace take {

namespace {

constexpr int ConnectMs = 1200;
constexpr int ListenerWaitMs = 4000;
constexpr int DroppingConnectMs = 300; // ".invalid": conecta e cai logo (capturas da tela)
constexpr int DropAfterMs = 700;

} // namespace

void SimulatedSignals::track(int id, const Input &input)
{
    if (input.kind != InputKind::Stream) {
        forget(id);
        return;
    }
    const StreamSource source = StreamSource::fromSettings(input.settings);
    const bool listener = StreamUrl::protocolOf(source.url) == StreamUrl::Protocol::Srt
        && source.srtMode == StreamSource::SrtMode::Listener;
    const bool drops = StreamUrl::hostOf(source.url).endsWith(QLatin1String(".invalid"));
    const int liveAfterMs = drops ? DroppingConnectMs : listener ? ListenerWaitMs : ConnectMs;

    ++m_generation[id];
    schedule(id, 0, InputSignal::Connecting);
    schedule(id, liveAfterMs, InputSignal::Live);
    if (drops)
        schedule(id, liveAfterMs + DropAfterMs, InputSignal::Lost);
}

void SimulatedSignals::forget(int id)
{
    m_generation.remove(id);
}

void SimulatedSignals::schedule(int id, int delayMs, InputSignal::Value signal)
{
    const int generation = m_generation.value(id);
    QTimer::singleShot(delayMs, this, [this, id, generation, signal] {
        if (m_generation.contains(id) && m_generation.value(id) == generation)
            emit changed(id, int(signal));
    });
}

} // namespace take
