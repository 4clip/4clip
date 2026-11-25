#pragma once

#include "InputId.h"
#include "InputSignal.h"
#include "SignalTracker.h"

#include <obs.h>

#include <unordered_map>
#include <utility>
#include <vector>

namespace fourclip {

// Lê o contador de sinal (ObsSignalProbe) de cada fonte de stream ou NDI e devolve só o que mudou:
// fonte nova (input criado ou refeito) começa em Connecting e é avisada; quem sumiu é esquecido
// sem aviso. A regra de estado é do SignalTracker; aqui só a leitura da libobs. Uma fonte que
// espera a porta (ObsStreamSource::waitsForPort) confere de novo a cada ListenerPortProbe::RetryMs:
// livre, liga e segue como Connecting; ainda ocupada, vira PortInUse, ou AddressMissing se o
// endereço de "Escutar em" não é deste computador (a primeira espera fica em Connecting: pode ser
// a fonte anterior do próprio input soltando a porta).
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
        qint64 nextPortCheckMs = 0;
        InputSignal::Value blockedBy = InputSignal::None; // conferida e ainda sem poder escutar
    };

    static bool blockedByPort(Watched &watched, qint64 nowMs);

    std::unordered_map<int, Watched> m_watched;
};

} // namespace fourclip
