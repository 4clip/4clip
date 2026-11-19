#pragma once

#include "ObsStinger.h"
#include "Transition.h"

#include <obs.hpp>

#include <functional>
#include <map>
#include <memory>
#include <optional>

namespace take {

// As fontes de transição da libobs que fazem as transições do Take, já configuradas para cada
// TransitionSpec:
//   Cut      cut_transition
//   Fade     fade_transition
//   Merge    take_merge_transition (ObsMergeTransition: dissolução aditiva)
//   Wipe     wipe_transition (luma wipe) com linear-h/linear-v e luma_invert para a direção
//   Stinger  obs_stinger_transition, uma por vídeo (ObsStinger), guardadas para a próxima vez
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
        obs_source_t *track = nullptr; // trilha do stinger para tocar junto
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

private:
    static constexpr int MaxStingers = 8; // 4 botões e alguns inputs com stinger próprio

    static void onTransitionStop(void *data, calldata_t *params);

    obs_source_t *create(const char *type);
    void listen(obs_source_t *transition);
    void forget(obs_source_t *transition);
    obs_source_t *fixed(TransitionKind kind) const;
    void configureWipe(WipeDirection direction);
    ObsStinger &stinger(const QString &videoPath);
    void dropStinger(const QString &videoPath);
    void evictIdleStinger();

    StopCallback m_onStop;
    std::map<TransitionKind, OBSSourceAutoRelease> m_fixed; // Cut, Fade, Merge, Wipe
    std::map<QString, std::unique_ptr<ObsStinger>> m_stingers;
    std::optional<WipeDirection> m_wipeDirection;
};

} // namespace take
