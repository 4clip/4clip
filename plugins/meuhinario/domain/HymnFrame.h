#pragma once

#include "MeuHinarioTypes.h"
#include "Presentation.h"
#include "PanelAliases.h"
#include "Slides.h"

namespace fourclip::meuhinario {

// O que um input Hinário desenha: a configuração, a tela atual na granularidade dela e se a letra
// aparece. A regra fica num lugar só: o quadro no ar (PresentationHub::redraw) e a prévia do
// "Adicionar input" (HymnDraftPreview) saem iguais. Dois HymnFrame iguais dão o mesmo quadro.
struct HymnFrame
{
    PresentationSetting setting;
    Slide slide;
    RenderOptions options;

    static HymnFrame of(const Presentation &show, const PresentationSetting &setting);

    bool operator==(const HymnFrame &) const = default;
};

} // namespace fourclip::meuhinario
