#include "HymnDraftPreview.h"

#include "PluginHost.h"
#include "PresentationHub.h"

namespace take::meuhinario {

namespace {

// Chave do quadro no FrameWriter próprio da prévia (pasta separada da dos inputs).
constexpr int DraftFrameKey = 0;

} // namespace

HymnDraftPreview::HymnDraftPreview(plugin::PluginHost *host, const PresentationHub *hub, HymnSource *source,
                                   const QString &framesDir, QObject *parent)
    : QObject(parent)
    , m_host(host)
    , m_hub(hub)
    , m_source(source)
    , m_frames(framesDir)
{
    Q_ASSERT(host && hub && source);
    connect(hub, &PresentationHub::changed, this, &HymnDraftPreview::hubChanged);
}

void HymnDraftPreview::show(const plugin::Draft &draft)
{
    m_draftId = draft.id;
    m_binding = InputBinding::fromState(draft.state);
    m_firstHymn.reset();
    m_fetching = false;
    m_sent = false;
    draw();
}

// O último quadro fica no disco até o próximo (o motor pode estar terminando de lê-lo).
void HymnDraftPreview::clear()
{
    m_draftId = 0;
    m_firstHymn.reset();
    m_fetching = false;
}

void HymnDraftPreview::libraryChanged()
{
    if (m_draftId != 0 && m_binding.firstHymn > 0 && !m_firstHymn && !m_fetching)
        draw();
}

void HymnDraftPreview::draw()
{
    if (m_binding.firstHymn <= 0) {
        send(m_hub->presentation(m_binding.presentation));
        return;
    }
    // Hino fora do cache vem da rede (e fica no cache, como ao abrir um hino na busca).
    const int draftId = m_draftId;
    m_fetching = true;
    m_source->fetch(m_binding.firstHymn, this, [this, draftId](std::optional<Hymn> hymn) {
        if (draftId != m_draftId)
            return;
        m_fetching = false;
        m_firstHymn = std::move(hymn);
        sendFirstHymn();
    });
}

// Com primeiro hino, o quadro só depende dele e da configuração: os passos da apresentação no ar
// não o mudam (send descarta o quadro igual) nem buscam o hino de novo.
void HymnDraftPreview::hubChanged()
{
    if (m_draftId == 0)
        return;
    if (m_binding.firstHymn <= 0)
        send(m_hub->presentation(m_binding.presentation));
    else if (m_firstHymn)
        sendFirstHymn();
}

// Sem o hino (sem internet, apagado), nada a mostrar: o diálogo avisa.
void HymnDraftPreview::sendFirstHymn()
{
    Presentation show;
    if (m_firstHymn)
        show.startHymn(*m_firstHymn);
    send(show);
}

void HymnDraftPreview::send(const Presentation &show)
{
    if (show.hymn().id <= 0) {
        send(std::nullopt); // nenhum hino: nada a mostrar ainda
        return;
    }
    send(HymnFrame::of(show, m_hub->settingFor(m_binding.settingId)));
}

// Quadro igual ao último enviado não é regravado: o hub avisa a cada passo de qualquer
// apresentação, e cada quadro novo é um PNG 1920x1080 e uma fonte nova na prévia do motor.
void HymnDraftPreview::send(const std::optional<HymnFrame> &frame)
{
    if (m_sent && frame == m_drawn)
        return;
    m_sent = true;
    m_drawn = frame;
    m_host->setDraftFrame(m_draftId, frame ? m_frames.write(DraftFrameKey, frame->setting, frame->slide, frame->options)
                                           : QString());
}

} // namespace take::meuhinario
