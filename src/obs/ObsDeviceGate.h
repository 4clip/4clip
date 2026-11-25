#pragma once

#include "Input.h"
#include "Project.h"

namespace fourclip {

// FOURCLIP_NO_DEVICES=1: o motor não abre câmera, tela nem microfone (capturas e checagens
// automáticas, ou testar a interface sem acender a luz da câmera). Sem a variável, nada muda.
namespace ObsDeviceGate {

bool devicesDisabled();
Input filter(Input input);
Project filter(Project project);

} // namespace ObsDeviceGate

} // namespace fourclip
