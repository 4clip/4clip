#pragma once

#include "FrameWriter.h"
#include "PanelServer.h"
#include "SlideOutput.h"

// Saída da tela do input (PNG, servidor local e panel.html) mora em plugins/common
// (takeplugin_common). Estes nomes deixam o código do Meu Hinário igual ao de antes da extração.
namespace take::meuhinario {

using plugincommon::FrameWriter;
using plugincommon::PanelServer;
using plugincommon::SlideOutput;

} // namespace take::meuhinario
