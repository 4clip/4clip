#pragma once

#include "DisplayStyle.h"
#include "PanelStyle.h"

namespace fourclip::biblia {

// O visual do panel.html (e do quadro em QPainter) para cada modelo do "EXIBIÇÃO", sem mexer no
// panel.html: Tela cheia = estilo full sem appearance (fundo padrão); Lower third = lower-third
// sem appearance (fundo transparente, caixa escura embaixo); Sobre a câmera = lower-third com
// appearance {boxEnabled false, boxPosition center, textShadow true} (só o texto com sombra,
// no meio, sobre a imagem). Texto branco, fonte 64 px em 1920, sem imagem de fundo.
namespace PanelLook {

inline constexpr int FontSize = 64;

plugincommon::PresentationSetting settingFor(const DisplayStyle &style);

} // namespace PanelLook

} // namespace fourclip::biblia
