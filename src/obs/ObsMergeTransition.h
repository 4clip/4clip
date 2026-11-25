#pragma once

namespace fourclip {

// Merge do 4clip na libobs: uma transição própria (OBS_SOURCE_TYPE_TRANSITION) que faz uma
// dissolução aditiva. As duas imagens somam: a antiga só começa a sumir na segunda metade e a
// nova já chega inteira na metade, então o meio fica mais claro que as duas. É o que distingue o
// Merge do Fade (que cruza as duas e escurece o meio quando são diferentes).
//
// Por que uma transição própria: o Merge do vMix "funde" os elementos parecidos das duas
// imagens, o que pede saber das camadas; nenhuma transição do obs-transitions (luma wipe,
// fade_to_color, slide, swipe) chega perto disso, e a dissolução aditiva é o efeito clássico de
// mesa de corte mais próximo, com um shader curto e sem arquivo .effect para empacotar.
namespace ObsMergeTransition {

// Id do tipo na libobs.
inline constexpr const char *Id = "fourclip_merge_transition";

// Registra o tipo se ainda não existe (a libobs esquece os tipos a cada obs_startup).
void registerType();

} // namespace ObsMergeTransition
} // namespace fourclip
