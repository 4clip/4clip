#include "SlideOutput.h"

#include "PanelMessage.h"
#include "PluginHost.h"

namespace fourclip::plugincommon {

SlideOutput::SlideOutput(plugin::PluginHost *host, const QString &framesDir)
    : m_host(host)
    , m_frames(framesDir)
{
}

// O quadro PNG sai também com a página: o host o guarda por baixo dela e volta a ele se o
// plugin for desativado (a página deixa de ser servida).
void SlideOutput::show(InputId input, const PresentationSetting &setting, const Slide &slide,
                       const RenderOptions &options)
{
    RenderOptions sized = options;
    sized.size = m_host->frameSize();
    const QString frame = m_frames.write(input, setting, slide, sized);
    if (!frame.isEmpty())
        m_host->setInputFrame(input, frame);
    if (m_host->showsWebPages())
        showPage(input, setting, slide, sized);
}

void SlideOutput::forget(InputId input)
{
    m_frames.forget(input);
    m_server.forget(input);
    m_pages.remove(input);
}

// Página transparente: o panel.html pinta o fundo na tela cheia e deixa o lower third vazado.
void SlideOutput::showPage(InputId input, const PresentationSetting &setting, const Slide &slide,
                           const RenderOptions &options)
{
    if (m_pages.value(input) != options.size) {
        const QUrl url = m_server.pageUrl(input);
        if (url.isEmpty() || !m_host->setInputWebPage(input, {url, options.size, true})) {
            m_pages.remove(input);
            return;
        }
        m_pages.insert(input, options.size);
    }
    const QString background = m_server.storagePath(setting.backgroundImageFile);
    m_server.publish(input, PanelMessage::state(setting, slide, options, background));
}

} // namespace fourclip::plugincommon
