#pragma once

#include "ObsStinger.h"
#include "ObsStingerCache.h"
#include "Transition.h"

#include <QList>

#include <obs.hpp>

#include <functional>
#include <map>

namespace fourclip {

// As fontes de transição da libobs que fazem as transições do 4clip, já configuradas para cada
// TransitionSpec:
//   Cut      cut_transition
//   Fade     fade_transition
//   Merge    fourclip_merge_transition (ObsMergeTransition: dissolução aditiva)
//   Wipe     wipe_transition (luma wipe), uma por direção (linear-h/linear-v e luma_invert), já
//            configuradas: um update na hora de rodar só valeria no quadro seguinte
//   Stinger  obs_stinger_transition, uma por vídeo e ponto de corte (ObsStinger), guardadas para
//            a próxima vez e pré-carregadas (ObsStingerCache)
// Tipo que a libobs não tem vira Fade. Uma transição não tem mixagens próprias (a libobs ignora
// obs_source_set_audio_mixers nela): o som vai às mixagens das fontes de dentro. As cenas dos
// inputs só têm o Master, e o ObsStinger faz o mesmo com o vídeo e a trilha do stinger.
class ObsTransitionSet
{
public:
    // Uma transição terminou. Atenção: vem de uma thread da libobs.
    using StopCallback = std::function<void()>;

    struct Automatic
    {
        obs_source_t *source = nullptr;
        int durationMs = 0;            // Stinger: a duração do vídeo
        const ObsStinger *stinger = nullptr; // a trilha dele toca junto
    };

    explicit ObsTransitionSet(StopCallback onStop);
    ~ObsTransitionSet();
    ObsTransitionSet(const ObsTransitionSet &) = delete;
    ObsTransitionSet &operator=(const ObsTransitionSet &) = delete;

    // Stinger: abre o vídeo e aplica ponto de corte e trilha (pode levar alguns quadros: chame
    // de novo enquanto Opening). Failed: o vídeo não existe ou não abriu. Os outros tipos: Ready.
    ObsStinger::State prepare(const TransitionSpec &spec);
    // Fonte configurada para rodar `spec` sozinha (Stinger: só depois de prepare() == Ready).
    Automatic automatic(const TransitionSpec &spec);
    // Fonte para a T-bar. O Stinger vira Fade: o vídeo dele toca no próprio ritmo e não acompanha
    // a barra (o OBS Studio também desliga a T-bar com stinger).
    obs_source_t *manual(const TransitionSpec &spec);
    obs_source_t *fade() const;

    // Pré-carga (Engine::preloadStingers): ver ObsStingerCache. Chame continuePreload() até
    // devolver false.
    void preload(const QList<StingerSettings> &stingers) { m_stingers.preload(stingers); }
    bool continuePreload() { return m_stingers.continuePreload(); }
    // Fim de cada transição: solta o stinger que a lista não usa mais e estava no ar.
    void releaseUnwanted() { m_stingers.releaseDeferred(); }

private:
    static void onTransitionStop(void *data, calldata_t *params);

    void listen(obs_source_t *transition);
    void forget(obs_source_t *transition);

    obs_source_t *create(const char *type, obs_data_t *settings);
    void createWipes();
    obs_source_t *fixed(TransitionKind kind) const;
    obs_source_t *wipe(WipeDirection direction) const;

    StopCallback m_onStop;
    std::map<TransitionKind, OBSSourceAutoRelease> m_fixed; // Cut, Fade, Merge
    std::map<WipeDirection, OBSSourceAutoRelease> m_wipes;
    ObsStingerCache m_stingers;
};

} // namespace fourclip
