#include "ObsStreamSignals.h"

#include "ListenerPortProbe.h"
#include "ObsSignalProbe.h"
#include "ObsStreamSource.h"

#include <unordered_set>

namespace fourclip {

std::vector<ObsStreamSignals::Change> ObsStreamSignals::poll(const std::vector<std::pair<int, obs_source_t *>> &sources,
                                                             qint64 nowMs)
{
    std::vector<Change> changes;
    std::unordered_set<int> seen;
    for (const auto &[key, source] : sources) {
        seen.insert(key);
        Watched &watched = m_watched[key];
        if (watched.source != source)
            watched = Watched{source, SignalTracker(), InputSignal::None, nowMs + ListenerPortProbe::RetryMs};
        const bool waiting = blockedByPort(watched, nowMs);
        const InputSignal::Value state = waiting && watched.blockedBy != InputSignal::None
                                             ? watched.blockedBy
                                             : watched.tracker.observe(ObsSignalProbe::frames(source).value_or(0), nowMs);
        if (state != watched.reported) {
            watched.reported = state;
            changes.emplace_back(key, state);
        }
    }
    std::erase_if(m_watched, [&seen](const auto &entry) { return !seen.contains(entry.first); });
    return changes;
}

bool ObsStreamSignals::blockedByPort(Watched &watched, qint64 nowMs)
{
    if (!ObsStreamSource::waitsForPort(watched.source))
        return false;
    if (nowMs < watched.nextPortCheckMs)
        return true;
    watched.nextPortCheckMs = nowMs + ListenerPortProbe::RetryMs;
    const ListenerPortProbe::State state = ObsStreamSource::startIfListenable(watched.source);
    if (state != ListenerPortProbe::State::Free) {
        watched.blockedBy = ListenerPortProbe::signalOf(state);
        return true;
    }
    watched.tracker = SignalTracker(); // a fonte começa agora: conectando
    return false;
}

} // namespace fourclip
