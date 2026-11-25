#pragma once

#include "FrameWriter.h"
#include "PanelServer.h"
#include "PluginTypes.h"

#include <QSet>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::plugincommon {

// Para onde vai a tela de um input Hinário. Com motor que desenha páginas web (obs-browser),
// o panel.html do Meu Hinário servido pelo PanelServer, com o estado por WebSocket (o input
// pede a página ao host uma vez; depois só mudam as mensagens). O quadro PNG desenhado em
// QPainter (FrameWriter) sai sempre: é a imagem sem obs-browser, se o host recusar a página ou
// depois de o plugin ser desativado.
class SlideOutput
{
public:
    SlideOutput(plugin::PluginHost *host, const QString &framesDir);

    void show(InputId input, const PresentationSetting &setting, const Slide &slide, const RenderOptions &options);
    // Input que saiu do preset: solta o quadro e a página.
    void forget(InputId input);

private:
    void showPage(InputId input, const PresentationSetting &setting, const Slide &slide, const RenderOptions &options);

    plugin::PluginHost *m_host = nullptr;
    FrameWriter m_frames;
    PanelServer m_server;
    QSet<InputId> m_pages; // inputs cuja página o host já aceitou
};

} // namespace fourclip::plugincommon
