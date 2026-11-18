#pragma once

#include "Engine.h"

#include <obs.hpp>

#include <utility>
#include <vector>

namespace take {

// Posição e estado das mídias (vídeo, lista) e os comandos de tocar/pausar/ir para um ponto.
class ObsMediaMonitor
{
public:
    struct Report
    {
        InputId input = NoInput;
        int positionMs = 0;
        int durationMs = 0;
        MediaState state = MediaState::None;
    };

    std::vector<Report> poll(const std::vector<std::pair<InputId, obs_source_t *>> &sources) const;
    static void command(obs_source_t *source, MediaCommand command);
    static void seek(obs_source_t *source, int positionMs);
};

} // namespace take
