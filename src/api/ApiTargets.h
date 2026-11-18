#pragma once

namespace take {

class InputModel;
class MediaController;
class MultiCorderController;
class OutputController;
class OverlayController;
class ReplayController;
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
    // Opcionais: sem eles, as funções e os campos do MultiCorder e do replay não existem.
    MultiCorderController *multiCorder = nullptr;
    ReplayController *replay = nullptr;
};

} // namespace take
