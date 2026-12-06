#include "DraftPreviewController.h"

#include "InputAvailability.h"
#include "InputDraft.h"
#include "InputModel.h"
#include "Logging.h"

namespace fourclip {

namespace {

// Estados da regra que não chegam ao motor (Ready vira Pending/Showing no controlador).
DraftPreviewController::Status statusFor(DraftPreview::Status status)
{
    switch (status) {
    case DraftPreview::Status::Problem: return DraftPreviewController::Problem;
    case DraftPreview::Status::Unsupported: return DraftPreviewController::Unsupported;
    case DraftPreview::Status::Empty:
    case DraftPreview::Status::Ready: return DraftPreviewController::Empty;
    }
    return DraftPreviewController::Empty;
}

} // namespace

DraftPreviewController::DraftPreviewController(Engine *engine, const InputModel *inputs, QObject *parent,
                                               int debounceMs)
    : QObject(parent)
    , m_engine(engine)
    , m_inputs(inputs)
    , m_media(new DraftMediaTransport(engine, this))
    , m_feed(new PluginDraftFeed(this))
{
    Q_ASSERT(engine);
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(debounceMs);
    connect(&m_debounce, &QTimer::timeout, this, &DraftPreviewController::pushToEngine);
    connect(engine, &Engine::inputSignalChanged, this, [this](int input, int signal) {
        if (input == DraftThumbnailKey && m_onEngine)
            setSignal(signal);
    });
    connect(m_feed, &PluginDraftFeed::frameReady, this, &DraftPreviewController::showPluginFrame);
    connect(m_feed, &PluginDraftFeed::ended, this, &DraftPreviewController::pluginEnded);
}

DraftPreviewController::~DraftPreviewController()
{
    dropEngineSource();
}

DraftPreviewController::Feed DraftPreviewController::feed() const
{
    switch (DraftPreview::feedOf(m_state.kind)) {
    case DraftPreview::Feed::Capture: return CaptureFeed;
    case DraftPreview::Feed::File: return FileFeed;
    case DraftPreview::Feed::Generated: return GeneratedFeed;
    }
    return GeneratedFeed;
}

QString DraftPreviewController::sharedName() const
{
    const Input *input = m_inputs ? m_inputs->find(m_state.sharedInput) : nullptr;
    return input ? input->name : QString();
}

bool DraftPreviewController::timeline() const
{
    return m_state.kind == InputKind::Video;
}

void DraftPreviewController::show(const QVariantMap &draft)
{
    m_draft = DraftPreview::sourceOf(InputDraft::toInput(draft, NoInput));
    evaluate();
    emit draftChanged();
}

void DraftPreviewController::clear()
{
    m_draft.reset();
    m_debounce.stop();
    dropEngineSource();
    setState(stateWith(Empty));
    emit draftChanged();
}

const Input *DraftPreviewController::shownDraft() const
{
    return m_state.status == Showing && m_draft ? &*m_draft : nullptr;
}

void DraftPreviewController::reload()
{
    if (!m_onEngine || !m_draft || !m_engine || m_debounce.isActive())
        return;
    m_engine->clearDraftPreview();
    m_onEngine.reset();
    pushToEngine();
}

void DraftPreviewController::refreshFile(const QString &file)
{
    if (m_draft && m_draft->settings.value(QStringLiteral("file")).toString() == file)
        reload();
}

void DraftPreviewController::retranslate()
{
    if (m_draft)
        evaluate();
}

void DraftPreviewController::evaluate()
{
    // O tipo que este computador não tem (o NDI sem runtime) nem chega à prévia: sem isso o
    // rascunho iria ao motor e ficaria "Conectando" para sempre.
    if (!InputAvailability::problem(m_draft->kind, m_engine).isEmpty()) {
        holdBack(stateWith(Unsupported));
        return;
    }
    const DraftPreview::Check check = DraftPreview::check(*m_draft);
    if (check.status != DraftPreview::Status::Ready) {
        holdBack(stateWith(statusFor(check.status), check.problem));
        return;
    }
    if (const InputId shared = sharedInputFor(*m_draft); shared != NoInput) {
        State state = stateWith(Sharing);
        state.sharedInput = shared;
        holdBack(state);
        return;
    }
    if (!m_engine || !m_engine->supportsDraftPreview() || !m_feed->draws(*m_draft)) {
        holdBack(stateWith(Unsupported));
        return;
    }
    schedule();
}

// Não há fonte a mostrar: a anterior sai na hora (sem esperar o debounce).
void DraftPreviewController::holdBack(const State &state)
{
    m_debounce.stop();
    dropEngineSource();
    setState(state);
}

void DraftPreviewController::schedule()
{
    if (m_feed->follows(*m_draft)) {
        m_debounce.stop(); // o plugin já acompanha este rascunho (só o nome mudou): fica como está
        return;
    }
    if (m_onEngine && DraftPreview::sameSource(*m_onEngine, *m_draft)) {
        m_debounce.stop(); // voltou ao que já está na tela: nada a refazer
        setState(stateWith(Showing));
        if (m_draft->kind == InputKind::Plugin)
            requestPluginFrame(); // o pedido saiu na mudança; o plugin volta a acompanhar
        return;
    }
    m_feed->cancel(); // o quadro antigo fica na tela até o novo, como as outras fontes
    m_debounce.start();
    setState(stateWith(Pending));
}

InputId DraftPreviewController::sharedInputFor(const Input &draft) const
{
    return m_inputs ? DraftPreview::sharedCapture(draft, m_inputs->inputs()) : NoInput;
}

void DraftPreviewController::pushToEngine()
{
    if (!m_draft || !m_engine)
        return;
    qCDebug(lcApp) << "Prévia do rascunho:" << InputKind::displayName(m_draft->kind);
    if (m_draft->kind == InputKind::Plugin)
        requestPluginFrame();
    else
        putOnEngine(*m_draft, *m_draft);
}

// `source` vai ao motor; `shown` é o rascunho que ela mostra (o de plugin vira imagem).
void DraftPreviewController::putOnEngine(const Input &source, const Input &shown)
{
    m_engine->setDraftPreview(source);
    m_onEngine = shown;
    m_media->attach(); // a mídia da fonte anterior não vale para a nova
    // Stream e NDI: o motor mede o sinal (conectando, recebendo, sem sinal) desde o começo.
    const bool measured = InputKind::receivesFromNetwork(shown.kind);
    setSignal(measured ? InputSignal::Connecting : InputSignal::None);
    setState(stateWith(Showing));
}

// O plugin responde agora ou depois (dado da rede), e de novo quando o que o rascunho mostraria
// muda. Até o primeiro quadro, a prévia continua como estava ("Preparando a prévia…").
void DraftPreviewController::requestPluginFrame()
{
    if (m_onEngine && m_onEngine->kind != InputKind::Plugin)
        releaseEngineSource(); // o plugin pode demorar (rede): a fonte de outro tipo não espera
    if (!m_feed->request(*m_draft))
        holdBack(stateWith(Unsupported));
}

void DraftPreviewController::showPluginFrame(const QString &imageFile)
{
    if (!m_engine || !m_feed->requested())
        return;
    if (imageFile.isEmpty()) { // o plugin ainda não tem o que mostrar (ex.: nenhum hino)
        releaseEngineSource();
        setState(stateWith(Empty));
        return;
    }
    putOnEngine(DraftPreview::frameSource(imageFile), *m_feed->requested());
}

// O plugin saiu com o diálogo aberto: o rascunho é avaliado de novo (sem ele, Unsupported).
void DraftPreviewController::pluginEnded()
{
    releaseEngineSource();
    if (m_draft)
        evaluate();
}

void DraftPreviewController::dropEngineSource()
{
    m_feed->cancel();
    releaseEngineSource();
}

void DraftPreviewController::releaseEngineSource()
{
    if (!m_onEngine)
        return;
    m_onEngine.reset();
    setSignal(InputSignal::None);
    m_media->detach();
    if (m_engine)
        m_engine->clearDraftPreview();
}

DraftPreviewController::State DraftPreviewController::stateWith(Status status, const QString &problem) const
{
    // Sem rascunho (diálogo fechado), o tipo fica o último: o cabeçalho não pisca ao fechar.
    return {status, problem, NoInput, m_draft ? m_draft->kind : m_state.kind};
}

void DraftPreviewController::setSignal(int signal)
{
    if (m_signal == signal)
        return;
    m_signal = signal;
    emit signalStateChanged();
}

void DraftPreviewController::setState(const State &state)
{
    if (m_state == state)
        return;
    m_state = state;
    m_media->setShown(m_state.status == Showing && timeline());
    emit statusChanged();
}

} // namespace fourclip

