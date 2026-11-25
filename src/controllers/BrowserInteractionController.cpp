#include "BrowserInteractionController.h"

#include "BrowserSource.h"
#include "DraftPreviewController.h"
#include "InputModel.h"
#include "Logging.h"

namespace fourclip {

namespace {

bool acceptsInteraction(const Input &input)
{
    return input.kind == InputKind::Browser && BrowserSource::fromSettings(input.settings).interact;
}

bool holdsPageButton(Qt::MouseButtons buttons)
{
    return buttons & (Qt::LeftButton | Qt::MiddleButton | Qt::RightButton);
}

PagePointer clamped(PagePointer pointer)
{
    pointer.position = PageInput::clampToFrame(pointer.position);
    return pointer;
}

} // namespace

BrowserInteractionController::BrowserInteractionController(Engine *engine, const InputModel *inputs,
                                                           const DraftPreviewController *draft, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_inputs(inputs)
    , m_draft(draft)
{
    Q_ASSERT(engine && inputs && draft);
    // Opção desligada nas propriedades ou input removido: o modo Interagir sai.
    connect(inputs, &InputModel::dataChanged, this, &BrowserInteractionController::revalidate);
    connect(inputs, &InputModel::rowsRemoved, this, &BrowserInteractionController::revalidate);
    // Outro preset: os ids se repetem entre projetos, então o input de mesmo id é outra página.
    connect(inputs, &InputModel::modelReset, this, &BrowserInteractionController::end);
    connect(draft, &DraftPreviewController::statusChanged, this, &BrowserInteractionController::refreshDraft);
    connect(draft, &DraftPreviewController::draftChanged, this, &BrowserInteractionController::refreshDraft);
}

bool BrowserInteractionController::available() const
{
    return m_engine && m_engine->supportsWebPages();
}

QString BrowserInteractionController::nameOf(InputId inputId) const
{
    const Input *input = m_inputs ? m_inputs->find(inputId) : nullptr;
    return input ? input->name : QString();
}

bool BrowserInteractionController::canInteract(int inputId) const
{
    const Input *input = m_inputs ? m_inputs->find(inputId) : nullptr;
    return input && available() && acceptsInteraction(*input);
}

bool BrowserInteractionController::begin(int inputId)
{
    if (!canInteract(inputId))
        return false;
    if (m_input == inputId)
        return true;
    end();
    m_input = inputId;
    m_inputName = nameOf(inputId);
    qCInfo(lcSwitcher) << "Interagindo com a página do input" << inputId;
    emit inputChanged();
    return true;
}

void BrowserInteractionController::end()
{
    if (m_input == NoInput)
        return;
    const DisplayTarget page{DisplayTarget::Kind::Input, m_input};
    m_input = NoInput;
    m_inputName.clear();
    if (m_engine) {
        m_engine->browserMouseLeave(page);
        m_engine->browserFocus(page, false);
    }
    emit inputChanged();
}

// Fora do quadro o mouse sai da página, a não ser com um botão apertado nela: aí o arrasto (seleção,
// slider) segue pela borda do quadro.
void BrowserInteractionController::move(VideoTarget::Value surface, const PagePointer &pointer)
{
    const auto page = pageFor(surface);
    if (!page)
        return;
    if (PageInput::insideFrame(pointer.position) || holdsPageButton(pointer.buttons))
        m_engine->browserMouseMove(*page, clamped(pointer));
    else
        m_engine->browserMouseLeave(*page);
}

void BrowserInteractionController::leave(VideoTarget::Value surface)
{
    if (const auto page = pageFor(surface))
        m_engine->browserMouseLeave(*page);
}

void BrowserInteractionController::click(VideoTarget::Value surface, const PagePointer &pointer,
                                         const PageClick &click)
{
    if (!PageInput::isPageButton(click.button) || click.clickCount < 1)
        return;
    // Soltar vale mesmo fora do quadro (na borda dele): o botão apertado na página não fica preso.
    if (click.released) {
        if (const auto page = pageFor(surface))
            m_engine->browserMouseClick(*page, clamped(pointer), click);
    } else if (const auto page = pageAt(surface, pointer)) {
        m_engine->browserMouseClick(*page, pointer, click);
    }
}

void BrowserInteractionController::wheel(VideoTarget::Value surface, const PagePointer &pointer, QPoint delta)
{
    if (delta.isNull())
        return;
    if (const auto page = pageAt(surface, pointer))
        m_engine->browserMouseWheel(*page, pointer, delta);
}

void BrowserInteractionController::key(VideoTarget::Value surface, const PageKey &key)
{
    if (const auto page = pageFor(surface))
        m_engine->browserKey(*page, key);
}

void BrowserInteractionController::focus(VideoTarget::Value surface, bool focused)
{
    if (const auto page = pageFor(surface))
        m_engine->browserFocus(*page, focused);
}

std::optional<DisplayTarget> BrowserInteractionController::pageFor(VideoTarget::Value surface) const
{
    if (!m_engine)
        return std::nullopt;
    if (surface == VideoTarget::Draft && m_draftInteractive)
        return DisplayTarget{DisplayTarget::Kind::Draft, NoInput};
    if (surface == VideoTarget::Input && m_input != NoInput)
        return DisplayTarget{DisplayTarget::Kind::Input, m_input};
    return std::nullopt;
}

std::optional<DisplayTarget> BrowserInteractionController::pageAt(VideoTarget::Value surface,
                                                                  const PagePointer &pointer) const
{
    return PageInput::insideFrame(pointer.position) ? pageFor(surface) : std::nullopt;
}

void BrowserInteractionController::revalidate()
{
    if (m_input == NoInput)
        return;
    if (!canInteract(m_input)) {
        end();
        return;
    }
    if (const QString name = nameOf(m_input); name != m_inputName) {
        m_inputName = name;
        emit inputChanged(); // renomeado nas propriedades: o título da janela acompanha
    }
}

// Ao deixar de aceitar, a página da prévia perde o mouse e o foco (a mesma página continua: a
// opção não a recria).
void BrowserInteractionController::refreshDraft()
{
    const Input *draft = m_draft ? m_draft->shownDraft() : nullptr;
    const bool interactive = draft && available() && acceptsInteraction(*draft);
    if (interactive == m_draftInteractive)
        return;
    if (m_draftInteractive && m_engine) {
        const DisplayTarget page{DisplayTarget::Kind::Draft, NoInput};
        m_engine->browserMouseLeave(page);
        m_engine->browserFocus(page, false);
    }
    m_draftInteractive = interactive;
    emit draftInteractiveChanged();
}

} // namespace fourclip
