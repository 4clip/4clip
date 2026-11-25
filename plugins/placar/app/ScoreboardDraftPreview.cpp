#include "ScoreboardDraftPreview.h"

#include "MatchHub.h"
#include "PlacarTexts.h"
#include "PluginHost.h"
#include "ScoreboardMessage.h"
#include "ScoreboardOutput.h"
#include "ScoreboardPainter.h"

namespace fourclip::placar {

namespace {

// Chave do quadro no FrameFiles próprio da prévia (pasta separada da dos inputs).
constexpr int DraftFrameKey = 0;

} // namespace

ScoreboardDraftPreview::ScoreboardDraftPreview(plugin::PluginHost *host, const MatchHub *hub,
                                               const QString &framesDir, QObject *parent)
    : QObject(parent)
    , m_host(host)
    , m_hub(hub)
    , m_frames(framesDir)
{
    Q_ASSERT(host && hub);
    connect(hub, &MatchHub::changed, this, &ScoreboardDraftPreview::draw);
}

void ScoreboardDraftPreview::show(const plugin::Draft &draft)
{
    m_draftId = draft.id;
    m_binding = InputBinding::fromState(draft.state);
    m_drawn.reset();
    draw();
}

// O último quadro fica no disco até o próximo (o motor pode estar terminando de lê-lo).
void ScoreboardDraftPreview::clear()
{
    m_draftId = 0;
}

void ScoreboardDraftPreview::draw()
{
    if (m_draftId == 0 || !m_hub)
        return;
    const ScoreboardView view = viewOfDraft();
    const QJsonObject drawn = ScoreboardMessage::state(view, m_binding.look);
    if (m_drawn == drawn)
        return;
    m_drawn = drawn;
    const QImage image = ScoreboardPainter::render(view, m_binding.look, ScoreboardOutput::FrameSize);
    m_host->setDraftFrame(m_draftId, m_frames.writeImage(DraftFrameKey, image));
}

ScoreboardView ScoreboardDraftPreview::viewOfDraft() const
{
    if (m_hub->hasMatch()) {
        ScoreboardView now = m_hub->view();
        now.clockAtMs = 0; // só a página usa; sem ele, quadro igual ao último não é regravado
        return now;
    }
    const DraftGame draft = m_binding.draft.value_or(DraftGame {});
    return PlacarTexts::viewOf(Match(draft.setup, PlacarTexts::withDefaults(draft.teams)), 0);
}

} // namespace fourclip::placar
