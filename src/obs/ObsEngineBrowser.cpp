// Input Navegador e páginas de plugin (fonte web local): browser_source do obs-browser, e o
// que fica "showing" (ObsShownInputs), de que a página depende para desenhar.

#include "Logging.h"
#include "ObsBrowserSource.h"
#include "ObsEngineParts.h"

namespace take {

void ObsEngine::setInputWebPage(InputId input, const BrowserSource &page)
{
    m_obs->scenes.setWebPage(input, page, m_format);
}

bool ObsEngine::supportsWebPages() const
{
    return ObsBrowserSource::available();
}

// Preview, miniaturas e displays de um input (as chaves especiais da grade não são inputs).
void ObsEngine::refreshShown()
{
    if (!m_obs->thumbnails)
        return; // antes de a libobs iniciar
    ObsShownInputs::Views views;
    views.preview = m_preview;
    for (int key : m_obs->thumbnails->keys()) {
        if (key >= 0)
            views.grid.append(key);
    }
    views.grid += m_obs->displays.inputTargets();
    m_obs->shown.show(views, m_obs->scenes);
}

void ObsEngine::reloadBrowser(InputId input)
{
    qCInfo(lcEngine) << "Recarregando a página do input" << input;
    m_obs->scenes.reloadBrowser(input);
}

} // namespace take
