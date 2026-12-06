#pragma once

#include "FrameLook.h"
#include "FrameRenderQueue.h"
#include "FrameWriter.h"
#include "PanelServer.h"
#include "PluginTypes.h"
#include "SlideRenderer.h"

#include <QHash>
#include <QSize>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::plugincommon {

// Para onde vai a tela de um input Hinário. Com motor que desenha páginas web (obs-browser),
// o panel.html do Meu Hinário servido pelo PanelServer, com o estado por WebSocket (o input
// pede a página ao host uma vez; depois só mudam as mensagens). O quadro desenhado em QPainter
// sai sempre: é a imagem sem obs-browser (o Windows), se o host recusar a página ou depois de o
// plugin ser desativado. Com o motor que aceita quadros em memória (acceptsFrameImages, a libobs),
// ele é desenhado fora da thread do Qt (FrameRenderQueue) e vai sem PNG; nos outros, o PNG do
// FrameWriter. Quadro e página têm a resolução do projeto (PluginHost::frameSize, pela regra do
// FrameLook), nunca a de `options.size`: o motor estica o quadro e encaixa a página, então outro
// tamanho sairia ampliado (borrado) ou deformado. A página é pedida de novo quando a resolução
// muda (o plugin redesenha em FourclipPlugin::frameSizeChanged).
class SlideOutput
{
public:
    SlideOutput(plugin::PluginHost *host, const QString &framesDir);

    void show(InputId input, const PresentationSetting &setting, const Slide &slide, const RenderOptions &options);
    // Input que saiu do preset: solta o quadro e a página.
    void forget(InputId input);

private:
    void drawInBackground(InputId input, const PresentationSetting &setting, const Slide &slide,
                          const RenderOptions &options);
    void writeFrame(InputId input, const PresentationSetting &setting, const Slide &slide,
                    const RenderOptions &options);
    void showPage(InputId input, const PresentationSetting &setting, const Slide &slide, const RenderOptions &options);

    plugin::PluginHost *m_host = nullptr;
    FrameLook m_look;
    FrameWriter m_frames;
    SlideRenderer m_renderer; // só na thread do m_queue
    PanelServer m_server;
    QHash<InputId, QSize> m_pages; // inputs cuja página o host já aceitou, com o tamanho dela
    FrameRenderQueue m_queue;      // por último: sai primeiro e espera o desenho que usa m_renderer
};

} // namespace fourclip::plugincommon
