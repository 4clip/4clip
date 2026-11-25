#include "ScoreboardOutput.h"

#include "PluginHost.h"
#include "ScoreboardMessage.h"
#include "ScoreboardPainter.h"

namespace fourclip::placar {

namespace {

// A página do placar (resources/scoreboard.html, prefixo /placar no qt_add_resources) em
// /sb/<token>; o resto do servidor é o mesmo do Meu Hinário e da Bíblia.
plugincommon::PanelServer::Options pageOptions()
{
    plugincommon::PanelServer::Options options;
    options.pathPrefix = QStringLiteral("/sb/");
    options.pageResource = QStringLiteral(":/placar/scoreboard.html");
    return options;
}

} // namespace

ScoreboardOutput::ScoreboardOutput(plugin::PluginHost *host, const QString &framesDir)
    : m_host(host)
    , m_frames(framesDir, FrameCompression)
    , m_server(pageOptions())
{
    Q_ASSERT(m_host);
}

// O PNG sai também com a página: o host o guarda por baixo dela e volta a ele se o plugin for
// desativado (a página deixa de ser servida).
void ScoreboardOutput::show(InputId input, const ScoreboardView &view, const ScoreboardLook &look)
{
    showFrame(input, view, look);
    if (m_host->showsWebPages() && ensurePage(input))
        m_server.publish(input, ScoreboardMessage::state(view, look));
}

void ScoreboardOutput::tick(InputId input, const ScoreboardView &view, const ScoreboardLook &look)
{
    if (!hasPage(input))
        showFrame(input, view, look);
}

void ScoreboardOutput::forget(InputId input)
{
    m_frames.forget(input);
    m_server.forget(input);
    m_pages.remove(input);
}

void ScoreboardOutput::showFrame(InputId input, const ScoreboardView &view, const ScoreboardLook &look)
{
    const QString frame = m_frames.writeImage(input, ScoreboardPainter::render(view, look, FrameSize));
    if (!frame.isEmpty())
        m_host->setInputFrame(input, frame);
}

// Página transparente em 1920×1080: a tela cheia pinta o próprio fundo.
bool ScoreboardOutput::ensurePage(InputId input)
{
    if (m_pages.contains(input))
        return true;
    const QUrl url = m_server.pageUrl(input);
    if (url.isEmpty() || !m_host->setInputWebPage(input, {url, FrameSize, true}))
        return false;
    m_pages.insert(input);
    return true;
}

} // namespace fourclip::placar
