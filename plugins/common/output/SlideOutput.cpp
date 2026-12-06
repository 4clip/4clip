#include "SlideOutput.h"

#include "PanelMessage.h"
#include "PluginHost.h"

namespace fourclip::plugincommon {

SlideOutput::SlideOutput(plugin::PluginHost *host, const QString &framesDir)
    : m_host(host)
    , m_look(host, framesDir)
    , m_frames(framesDir)
    , m_queue([host](InputId input, const QImage &image) { host->setInputFrameImage(input, image); })
{
}

// O quadro sai também com a página: o host o guarda por baixo dela e volta a ele se o plugin for
// desativado (a página deixa de ser servida). Fundo transparente: a imagem de fundo vai já sem o
// preto (FrameLook), no quadro e na página.
void SlideOutput::show(InputId input, const PresentationSetting &setting, const Slide &slide,
                       const RenderOptions &options)
{
    const RenderOptions sized = m_look.sized(options);
    if (m_host->acceptsFrameImages())
        drawInBackground(input, setting, slide, sized);
    else
        writeFrame(input, m_look.settingFor(setting, sized), slide, sized);
    if (m_host->showsWebPages())
        showPage(input, m_look.settingFor(setting, sized), slide, sized);
}

void SlideOutput::forget(InputId input)
{
    m_queue.cancel(input);
    m_frames.forget(input);
    m_server.forget(input);
    m_pages.remove(input);
}

// O fundo sem o preto (FrameLook, que pode converter e gravar a imagem) também fica fora da
// thread do Qt. m_look é só lido aqui; o tamanho do projeto já veio em `options`.
void SlideOutput::drawInBackground(InputId input, const PresentationSetting &setting, const Slide &slide,
                                   const RenderOptions &options)
{
    m_queue.request(input, [this, setting, slide, options] {
        return m_renderer.render(m_look.settingFor(setting, options), slide, options);
    });
}

void SlideOutput::writeFrame(InputId input, const PresentationSetting &setting, const Slide &slide,
                             const RenderOptions &options)
{
    const QString frame = m_frames.write(input, setting, slide, options);
    if (!frame.isEmpty())
        m_host->setInputFrame(input, frame);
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
