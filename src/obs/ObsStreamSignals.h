#pragma once

#include "InputId.h"
#include "InputSignal.h"
#include "SignalTracker.h"

#include <obs.h>

#include <unordered_map>
#include <utility>
#include <vector>

namespace take {

// Lê o contador de sinal (ObsSignalProbe) de cada fonte de stream e devolve só o que mudou:
// fonte nova (input criado ou refeito) começa em Connecting e é avisada; quem sumiu é esquecido
// sem aviso. A regra de estado é do SignalTracker; aqui só a leitura da libobs.
class ObsStreamSignals
{
public:
    using Change = std::pair<int, InputSignal::Value>;

    // `sources`: chave (id do input, ou DraftThumbnailKey) e a fonte com contador.
    std::vector<Change> poll(const std::vector<std::pair<int, obs_source_t *>> &sources, qint64 nowMs);

private:
    struct Watched
    {
        obs_source_t *source = nullptr; // só para comparar (fonte refeita = outra)
        SignalTracker tracker;
        InputSignal::Value reported = InputSignal::None;
    };

    std::unordered_map<int, Watched> m_watched;
};

} // namespace take
