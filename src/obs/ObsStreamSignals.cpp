#include "ObsStreamSignals.h"

#include "ObsSignalProbe.h"

#include <unordered_set>

namespace take {

std::vector<ObsStreamSignals::Change> ObsStreamSignals::poll(const std::vector<std::pair<int, obs_source_t *>> &sources,
                                                             qint64 nowMs)
{
    std::vector<Change> changes;
    std::unordered_set<int> seen;
    for (const auto &[key, source] : sources) {
        seen.insert(key);
        Watched &watched = m_watched[key];
        if (watched.source != source)
            watched = Watched{source, SignalTracker(), InputSignal::None};
        const InputSignal::Value state = watched.tracker.observe(ObsSignalProbe::frames(source).value_or(0), nowMs);
        if (state != watched.reported) {
            watched.reported = state;
            changes.emplace_back(key, state);
        }
    }
    std::erase_if(m_watched, [&seen](const auto &entry) { return !seen.contains(entry.first); });
    return changes;
}

} // namespace take
