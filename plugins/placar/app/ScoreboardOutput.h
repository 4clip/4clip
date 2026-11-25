#pragma once

#include "FrameFiles.h"
#include "InputId.h"
#include "PanelServer.h"
#include "ScoreboardLook.h"
#include "ScoreboardView.h"

#include <QSet>
#include <QSize>
#include <QString>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::placar {

// Para onde vai o placar de cada input (como o SlideOutput do Meu Hinário):
// 1. com motor que desenha páginas web (obs-browser), a scoreboard.html servida pelo
//    PanelServer comum em /sb/<token>, com o estado por WebSocket só quando algo muda; o relógio
//    corre dentro da página;
// 2. sempre, o quadro PNG (ScoreboardPainter), que fica se o plugin for desativado e é a imagem
//    sem obs-browser. Sem página e com o relógio correndo, um PNG novo a cada segundo (tick);
//    com página, o PNG só muda nas mudanças do jogo.
class ScoreboardOutput
{
public:
    static inline const QSize FrameSize {1920, 1080};
    static constexpr int FrameCompression = 1; // quase tudo transparente: comprimir pouco custa menos CPU

    ScoreboardOutput(plugin::PluginHost *host, const QString &framesDir);

    void show(InputId input, const ScoreboardView &view, const ScoreboardLook &look);
    // O segundo do relógio virou: só o PNG dos inputs sem página.
    void tick(InputId input, const ScoreboardView &view, const ScoreboardLook &look);
    // Input que saiu do preset: solta o quadro e a página.
    void forget(InputId input);
    bool hasPage(InputId input) const { return m_pages.contains(input); }

private:
    void showFrame(InputId input, const ScoreboardView &view, const ScoreboardLook &look);
    bool ensurePage(InputId input);

    plugin::PluginHost *m_host = nullptr;
    plugincommon::FrameFiles m_frames;
    plugincommon::PanelServer m_server;
    QSet<InputId> m_pages; // inputs cuja página o host já aceitou
};

} // namespace fourclip::placar
