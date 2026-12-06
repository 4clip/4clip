#pragma once

#include "FrameLook.h"
#include "FrameWriter.h"
#include "PanelServer.h"
#include "SlideOutput.h"

// Saída da tela do input (PNG, servidor local e panel.html) mora em plugins/common
// (fourclipplugin_common). Estes nomes deixam o código do Meu Hinário igual ao de antes da extração.
namespace fourclip::meuhinario {

using plugincommon::FrameLook;
using plugincommon::FrameWriter;
using plugincommon::PanelServer;
using plugincommon::SlideOutput;

} // namespace fourclip::meuhinario
