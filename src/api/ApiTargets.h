#pragma once

namespace take {

class InputModel;
class MediaController;
class OutputController;
class OverlayController;
class SwitcherController;

// Os controladores que a API comanda e observa. A API não tem regra própria de switcher:
// faz o mesmo que os botões e os atalhos fazem.
struct ApiTargets
{
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    OutputController *output = nullptr;
    MediaController *media = nullptr;
};

} // namespace take
