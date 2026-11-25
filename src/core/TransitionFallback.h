#pragma once

#include "Transition.h"

#include <functional>

namespace fourclip {

// O que fazer quando a transição pedida não pode rodar como está configurada. Hoje só o
// Stinger depende de arquivo: sem vídeo ele vira Fade com a mesma duração, para nunca deixar
// a tela preta nem travar a troca.
struct PlayableTransition
{
    enum class Fallback {
        None,         // roda como está
        NoVideo,      // Stinger sem vídeo escolhido: Fade, sem aviso (o botão já mostra)
        MissingVideo, // o vídeo escolhido não existe mais: Fade, com aviso ao operador
    };

    TransitionSpec spec;
    Fallback fallback = Fallback::None;

    using FileExists = std::function<bool(const QString &)>;
    static PlayableTransition of(const TransitionSpec &configured, const FileExists &exists);
};

} // namespace fourclip
