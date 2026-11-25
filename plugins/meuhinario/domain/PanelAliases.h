#pragma once

#include "PanelMessage.h"
#include "RenderOptions.h"
#include "SlideRenderer.h"

// O desenho da tela mora em plugins/common (fourclipplugin_render). Estes nomes deixam o código do
// Meu Hinário igual ao de antes da extração.
namespace fourclip::meuhinario {

using plugincommon::RenderOptions;
using plugincommon::SlideRenderer;
namespace PanelMessage = plugincommon::PanelMessage;

} // namespace fourclip::meuhinario
