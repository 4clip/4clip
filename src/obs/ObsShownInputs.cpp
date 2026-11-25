#include "ObsShownInputs.h"

#include "ObsInputScenes.h"

#include <algorithm>

namespace fourclip {

namespace {

void add(std::vector<OBSSource> &sources, obs_source_t *source)
{
    if (source && std::none_of(sources.cbegin(), sources.cend(), [source](const OBSSource &each) {
            return each.Get() == source;
        }))
        sources.emplace_back(source);
}

} // namespace

ObsShownInputs::~ObsShownInputs()
{
    clear();
}

// As novas marcas entram antes de as antigas saírem: uma cena que continua à vista não passa
// por "escondida" (o que fecharia uma página que pausa fora do ar).
void ObsShownInputs::show(const Views &views, const ObsInputScenes &scenes)
{
    std::vector<OBSSource> next = wanted(views, scenes);
    for (const OBSSource &source : next)
        obs_source_inc_showing(source);
    clear();
    m_shown = std::move(next);
}

void ObsShownInputs::clear()
{
    for (const OBSSource &source : m_shown)
        obs_source_dec_showing(source);
    m_shown.clear();
}

std::vector<OBSSource> ObsShownInputs::wanted(const Views &views, const ObsInputScenes &scenes)
{
    std::vector<OBSSource> sources;
    add(sources, scenes.sceneSource(views.preview));
    for (InputId input : views.grid) {
        if (!scenes.pausesOffAir(input))
            add(sources, scenes.sceneSource(input));
    }
    return sources;
}

} // namespace fourclip
