// Sinal dos inputs Stream e NDI (conectando, ao vivo, sem sinal), lido junto com as mídias.

#include "ObsEngineParts.h"
#include "ObsStreamSource.h"

#include <algorithm>

namespace fourclip {

namespace {

constexpr qint64 NsPerMs = 1'000'000;

obs_source_t *sourceOf(const std::vector<std::pair<int, obs_source_t *>> &sources, int key)
{
    const auto it = std::find_if(sources.cbegin(), sources.cend(), [key](const auto &each) { return each.first == key; });
    return it != sources.cend() ? it->second : nullptr;
}

} // namespace

void ObsEngine::publishSignals()
{
    std::vector<std::pair<int, obs_source_t *>> sources;
    for (const auto &[input, source] : m_obs->scenes.probedSources())
        sources.emplace_back(input, source);
    if (obs_source_t *draft = m_obs->draft.probedSource())
        sources.emplace_back(DraftThumbnailKey, draft);

    const qint64 nowMs = qint64(os_gettime_ns() / NsPerMs);
    for (const auto &[key, signal] : m_obs->streamSignals.poll(sources, nowMs)) {
        if (signal == InputSignal::Lost)
            ObsStreamSource::stopIfManual(sourceOf(sources, key));
        emit inputSignalChanged(key, int(signal));
    }
}

} // namespace fourclip
