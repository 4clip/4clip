#include "HymnDraftPreview.h"

#include "HymnDraftStanzas.h"
#include "PluginHost.h"
#include "PresentationHub.h"

namespace fourclip::meuhinario {

namespace {

// Chave do quadro no FrameWriter próprio da prévia (pasta separada da dos inputs).
constexpr int DraftFrameKey = 0;

} // namespace

HymnDraftPreview::HymnDraftPreview(plugin::PluginHost *host, const PresentationHub *hub, HymnSource *source,
                                   HymnDraftStanzas *stanzas, const QString &framesDir, QObject *parent)
    : QObject(parent)
    , m_host(host)
    , m_hub(hub)
    , m_source(source)
    , m_stanzas(stanzas)
    , m_frames(framesDir)
    , m_look(host, framesDir)
{
    Q_ASSERT(host && hub && source && stanzas);
    connect(hub, &PresentationHub::changed, this, &HymnDraftPreview::hubChanged);
}

// Rascunho novo com o mesmo primeiro hino (outra estrofe, outra configuração): o hino que já
// veio (ou está vindo) serve; só o quadro é refeito, com o id do rascunho novo.
void HymnDraftPreview::show(const plugin::Draft &draft)
{
    const InputBinding next = InputBinding::fromState(draft.state);
    const bool keep = keepsFirstHymn(next);
    m_draftId = draft.id;
    m_binding = next;
    m_sent = false;
    if (!keep) {
        forgetFirstHymn();
        draw();
    } else if (m_firstHymn) {
        sendFirstHymn();
    } // senão a busca em andamento responde a este rascunho
}

// O último quadro fica no disco até o próximo (o motor pode estar terminando de lê-lo).
void HymnDraftPreview::clear()
{
    m_draftId = 0;
    forgetFirstHymn();
}

bool HymnDraftPreview::keepsFirstHymn(const InputBinding &next) const
{
    return m_draftId != 0 && next.firstHymn > 0 && next.firstHymn == m_binding.firstHymn
           && (m_firstHymn || m_fetching);
}

void HymnDraftPreview::forgetFirstHymn()
{
    m_firstHymn.reset();
    m_fetching = false;
    ++m_fetchRound;
    m_stanzas->clear();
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
    const int round = ++m_fetchRound;
    m_fetching = true;
    m_source->fetch(m_binding.firstHymn, this, [this, round](std::optional<Hymn> hymn) {
        if (round != m_fetchRound)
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
        m_stanzas->show(m_firstHymn, show.startHymnAt(*m_firstHymn, m_binding.firstVerse));
    else
        m_stanzas->clear();
    send(show);
}

// O tamanho do projeto entra no quadro comparado: mudou a resolução com o diálogo aberto (o hub
// redesenha e avisa), a prévia é refeita.
void HymnDraftPreview::send(const Presentation &show)
{
    if (show.hymn().id <= 0) {
        send(std::nullopt); // nenhum hino: nada a mostrar ainda
        return;
    }
    HymnFrame frame = m_hub->frameFor(show, m_binding);
    frame.options = m_look.sized(frame.options);
    send(frame);
}

// Quadro igual ao último enviado não é regravado: o hub avisa a cada passo de qualquer
// apresentação, e cada quadro novo é um PNG do tamanho do projeto e uma fonte nova na prévia do motor.
void HymnDraftPreview::send(const std::optional<HymnFrame> &frame)
{
    if (m_sent && frame == m_drawn)
        return;
    m_sent = true;
    m_drawn = frame;
    m_host->setDraftFrame(m_draftId, frame ? write(*frame) : QString());
}

// Como o SlideOutput faz no ar: fundo transparente com a imagem já sem o preto.
QString HymnDraftPreview::write(const HymnFrame &frame)
{
    return m_frames.write(DraftFrameKey, m_look.settingFor(frame.setting, frame.options), frame.slide, frame.options);
}

} // namespace fourclip::meuhinario
