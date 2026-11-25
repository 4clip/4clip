#pragma once

#include "Engine.h"

#include <QSet>

#include <obs.hpp>

#include <utility>
#include <vector>

namespace fourclip {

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

    // Um relatório por fonte de mídia e, para quem tinha mídia na leitura anterior e não tem
    // mais (lista que passou para uma imagem, input removido), um "sem mídia": senão a tela
    // fica com o tempo do vídeo anterior.
    std::vector<Report> poll(const std::vector<std::pair<InputId, obs_source_t *>> &sources);
    static void command(obs_source_t *source, MediaCommand command);
    static void seek(obs_source_t *source, int positionMs);

private:
    QSet<InputId> m_withMedia; // na última leitura
};

} // namespace fourclip
