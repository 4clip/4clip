// Input Navegador e páginas de plugin (fonte web local): browser_source do obs-browser, o que
// fica "showing" (ObsShownInputs), de que a página depende para desenhar, e o mouse e o teclado
// do operador na página ("Permitir interação", ObsPageInput).

#include "Logging.h"
#include "ObsBrowserSource.h"
#include "ObsEngineParts.h"
#include "ObsPageInput.h"

namespace fourclip {

void ObsEngine::setInputWebPage(InputId input, const BrowserSource &page)
{
    const ObsSourcesRebuild rebuild(m_obs->sourceHolders(), input); // a página nova pode ser a fonte do solo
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
    if (m_obs->ndi)
        views.grid += m_obs->ndi->inputTargets(); // o input numa saída NDI está sendo mostrado
    m_obs->shown.show(views, m_obs->scenes);
}

void ObsEngine::reloadBrowser(InputId input)
{
    qCInfo(lcEngine) << "Recarregando a página do input" << input;
    m_obs->scenes.reloadBrowser(input);
}

obs_source_t *ObsEngine::pageScene(const DisplayTarget &page) const
{
    switch (page.kind) {
    case DisplayTarget::Kind::Draft: return m_obs->draft.source();
    case DisplayTarget::Kind::Input: return m_obs->scenes.sceneSource(page.input);
    case DisplayTarget::Kind::Preview:
    case DisplayTarget::Kind::Program: return nullptr;
    }
    return nullptr;
}

void ObsEngine::browserMouseMove(const DisplayTarget &page, const PagePointer &pointer)
{
    if (const auto hit = ObsPageInput::locate(pageScene(page), pointer.position, {m_format.width, m_format.height}))
        ObsPageInput::move(*hit, pointer);
}

void ObsEngine::browserMouseLeave(const DisplayTarget &page)
{
    if (obs_source_t *source = ObsPageInput::pageOf(pageScene(page)))
        ObsPageInput::leave(source);
}

void ObsEngine::browserMouseClick(const DisplayTarget &page, const PagePointer &pointer, const PageClick &click)
{
    const auto hit = ObsPageInput::locate(pageScene(page), pointer.position, {m_format.width, m_format.height});
    // O soltar vale mesmo fora: o botão apertado na página não fica preso nela.
    if (hit && (hit->inside || click.released))
        ObsPageInput::click(*hit, pointer, click);
}

void ObsEngine::browserMouseWheel(const DisplayTarget &page, const PagePointer &pointer, QPoint delta)
{
    const auto hit = ObsPageInput::locate(pageScene(page), pointer.position, {m_format.width, m_format.height});
    if (hit && hit->inside)
        ObsPageInput::wheel(*hit, pointer, delta);
}

void ObsEngine::browserKey(const DisplayTarget &page, const PageKey &key)
{
    if (obs_source_t *source = ObsPageInput::pageOf(pageScene(page)))
        ObsPageInput::key(source, key);
}

void ObsEngine::browserFocus(const DisplayTarget &page, bool focused)
{
    if (obs_source_t *source = ObsPageInput::pageOf(pageScene(page)))
        ObsPageInput::focus(source, focused);
}

} // namespace fourclip
