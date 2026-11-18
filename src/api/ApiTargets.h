#pragma once

namespace take {

class AudioModel;
class AudioRouting;
class AudioSettingsController;
class InputModel;
class MediaController;
class MultiCorderController;
class OutputController;
class OverlayController;
class ReplayController;
class SwitcherController;

// O mixer de áudio para a API: canais (volume, mudo), roteamento para os buses e os buses.
struct ApiAudioTargets
{
    AudioModel *channels = nullptr;
    AudioRouting *routing = nullptr;
    AudioSettingsController *settings = nullptr;

    bool available() const { return channels && routing && settings; }
};

// Os controladores que a API comanda e observa. A API não tem regra própria de switcher:
// faz o mesmo que os botões e os atalhos fazem.
struct ApiTargets
{
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    OutputController *output = nullptr;
    MediaController *media = nullptr;
    // Opcionais: sem eles, as funções e os campos do MultiCorder, do replay e do áudio não existem.
    MultiCorderController *multiCorder = nullptr;
    ReplayController *replay = nullptr;
    ApiAudioTargets audio = {}; // "= {}": quem não usa áudio omite o campo sem aviso
};

} // namespace take
