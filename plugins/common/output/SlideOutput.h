#pragma once

#include "FrameWriter.h"
#include "PanelServer.h"
#include "PluginTypes.h"

#include <QHash>
#include <QSize>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::plugincommon {

// Para onde vai a tela de um input Hinário. Com motor que desenha páginas web (obs-browser),
// o panel.html do Meu Hinário servido pelo PanelServer, com o estado por WebSocket (o input
// pede a página ao host uma vez; depois só mudam as mensagens). O quadro PNG desenhado em
// QPainter (FrameWriter) sai sempre: é a imagem sem obs-browser, se o host recusar a página ou
// depois de o plugin ser desativado. Quadro e página têm a resolução do projeto
// (PluginHost::frameSize), nunca a de `options.size`: o motor estica o PNG e encaixa a página,
// então outro tamanho sairia ampliado (borrado) ou deformado. A página é pedida de novo quando a
// resolução muda (o plugin redesenha em FourclipPlugin::frameSizeChanged).
class SlideOutput
{
public:
    SlideOutput(plugin::PluginHost *host, const QString &framesDir);

    void show(InputId input, const PresentationSetting &setting, const Slide &slide, const RenderOptions &options);
    // Input que saiu do preset: solta o quadro e a página.
    void forget(InputId input);

private:
    PresentationSetting lookFor(const PresentationSetting &setting, const RenderOptions &options) const;
    void showPage(InputId input, const PresentationSetting &setting, const Slide &slide, const RenderOptions &options);

    plugin::PluginHost *m_host = nullptr;
    QString m_framesDir;
    FrameWriter m_frames;
    PanelServer m_server;
    QHash<InputId, QSize> m_pages; // inputs cuja página o host já aceitou, com o tamanho dela
};

} // namespace fourclip::plugincommon
