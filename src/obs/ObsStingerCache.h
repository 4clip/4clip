#pragma once

#include "ObsStinger.h"
#include "ObsVideoDurations.h"
#include "Transition.h"

#include <QList>
#include <QString>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace fourclip {

// Os stingers abertos (ObsStinger), um por vídeo e ponto de corte, guardados para a próxima vez,
// e a pré-carga deles (Engine::preloadStingers).
//
// Quem fica aberto:
//   - os da lista de pré-carga (até MaxPreloaded), que só saem quando somem da lista;
//   - os abertos no uso fora da lista, que saem pelo limite (MaxStingers, sempre um que não está
//     no ar e, de preferência, fora da lista: as vagas a mais garantem que a lista não perde
//     nenhum).
// Uma lista nova solta na hora o que ela não usa; o que estava no ar ou em uso sai no fim da
// transição seguinte (releaseDeferred). O stinger da transição em curso ou à espera nunca sai.
class ObsStingerCache
{
public:
    // Um ObsStinger foi criado ou vai ser destruído (ObsTransitionSet escuta o transition_stop).
    using SourceHook = std::function<void(obs_source_t *)>;

    static constexpr int MaxPreloaded = 8;               // 4 botões e alguns inputs com stinger próprio
    static constexpr int MaxStingers = MaxPreloaded + 2; // + o do uso fora da lista e o no ar
    static constexpr int MaxParallelOpens = 2;           // o prazo de abrir (OpenTimeoutMs) vale de verdade

    ObsStingerCache(SourceHook onCreated, SourceHook onDestroyed);
    ~ObsStingerCache();
    ObsStingerCache(const ObsStingerCache &) = delete;
    ObsStingerCache &operator=(const ObsStingerCache &) = delete;

    // O stinger que uma transição vai rodar (o uso): abre o vídeo, aplica corte e trilha. Chame
    // de novo enquanto Opening. Failed: o vídeo não existe ou não abriu.
    ObsStinger::State prepare(const StingerSettings &settings);
    // Já preparado (Ready) e a duração do vídeo; senão nullptr.
    std::pair<const ObsStinger *, int> ready(const StingerSettings &settings);
    // Esquece o stinger em uso (a transição seguinte não é um stinger).
    void clearInUse() { m_inUse.reset(); }

    // Guarda a lista (até MaxPreloaded, um por vídeo e ponto de corte) e solta o que saiu dela.
    // Depois chame continuePreload() até devolver false: cada passo só confere o que a libobs
    // já abriu, com no máximo MaxParallelOpens vídeos abrindo ao mesmo tempo.
    void preload(const QList<StingerSettings> &stingers);
    bool continuePreload();
    // Fim de uma transição: solta o que uma lista nova não usa e estava no ar ou em uso.
    void releaseDeferred();

private:
    using StingerKey = std::pair<QString, int>; // vídeo e ponto de corte em ms

    ObsStinger::State open(const StingerSettings &settings);
    ObsStinger &stinger(const StingerKey &key);
    void dropStinger(const StingerKey &key);
    void evictIdleStinger();
    bool matches(const StingerSettings &settings, const StingerKey &key) const;
    bool isWanted(const StingerKey &key) const;
    bool isBusy(const StingerKey &key) const;
    void releaseUnwanted();
    void releaseOrDefer(const StingerKey &key);
    void forgetAbandonedOpenings();

    SourceHook m_onCreated;
    SourceHook m_onDestroyed;
    ObsVideoDurations m_durations;
    std::map<StingerKey, std::unique_ptr<ObsStinger>> m_stingers;
    std::vector<StingerSettings> m_wanted;  // a última lista de pré-carga
    std::vector<StingerSettings> m_opening; // os dela que ainda abrem
    std::set<StingerKey> m_releaseLater;    // fora da lista, mas no ar ou em uso
    std::optional<StingerSettings> m_inUse; // o da transição em curso ou à espera
};

} // namespace fourclip
