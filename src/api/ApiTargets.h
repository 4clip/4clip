#pragma once

namespace fourclip {

class AudioModel;
class AudioRouting;
class AudioSettingsController;
class BrowserController;
class InputModel;
class MediaController;
class MultiCorderController;
class OutputController;
class OverlayController;
class PluginRegistry;
class ReplayController;
class SwitcherController;
class TransitionsController;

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
    // Opcional: sem ele, não existem Transition1..4, Stinger1..4, SetTransitionEffect/Duration1..4,
    // o "transitions" do state nem as transições do obs-websocket. O `Transition` por nome existe sempre.
    TransitionsController *transitions = nullptr;
    // Opcional: sem ele, não existem PluginAction e as funções do hinário (Hymn…), nem os estados
    // de plugins ("hymnal") no state.
    PluginRegistry *plugins = nullptr;
    // Opcional: sem ele, não existe BrowserReload.
    BrowserController *browser = nullptr;
};

} // namespace fourclip
