#include "BibleDraftPreview.h"

#include "LoadedVersions.h"
#include "PluginHost.h"
#include "ReadingHub.h"

namespace fourclip::biblia {

namespace {

// Chave do quadro no FrameWriter próprio da prévia (pasta separada da dos inputs).
constexpr int DraftFrameKey = 0;

} // namespace

BibleDraftPreview::BibleDraftPreview(plugin::PluginHost *host, const ReadingHub *hub, LoadedVersions *versions,
    const QString &framesDir, QObject *parent)
    : QObject(parent)
    , m_host(host)
    , m_hub(hub)
    , m_versions(versions)
    , m_frames(framesDir)
{
    Q_ASSERT(host && hub && versions);
    connect(hub, &ReadingHub::changed, this, &BibleDraftPreview::draw);
    connect(versions, &LoadedVersions::loaded, this, &BibleDraftPreview::draw);
}

void BibleDraftPreview::show(const plugin::Draft &draft)
{
    m_draftId = draft.id;
    m_binding = BibleBinding::fromState(draft.state);
    m_sent = false;
    draw();
}

// O último quadro fica no disco até o próximo (o motor pode estar terminando de lê-lo).
void BibleDraftPreview::clear()
{
    m_draftId = 0;
}

void BibleDraftPreview::draw()
{
    if (m_draftId == 0)
        return;
    const BibleReading reading = readingOf();
    const Passage &passage = reading.passage();
    const PassageText &text = m_hub->view().text();
    if (!passage.isValid()) {
        send(std::nullopt); // nada escolhido e nada sendo lido
        return;
    }
    if (!text.version(passage.version)) {
        if (text.isInstalled(passage.version))
            m_versions->load(passage.version); // volta por `loaded`
        send(std::nullopt);
        return;
    }
    send(m_hub->view().frameOf(m_binding.style, reading));
}

BibleReading BibleDraftPreview::readingOf() const
{
    if (!m_binding.firstPassage.isValid())
        return m_hub->reading();
    BibleReading reading;
    if (reading.open(m_binding.firstPassage, true) && m_binding.firstVerse > 0)
        reading.jumpToVerse(m_binding.firstVerse);
    return reading;
}

void BibleDraftPreview::send(const std::optional<ReadingFrame> &frame)
{
    if (m_sent && frame == m_drawn)
        return;
    m_sent = true;
    m_drawn = frame;
    m_host->setDraftFrame(m_draftId,
        frame ? m_frames.write(DraftFrameKey, frame->setting, frame->slide, frame->options) : QString());
}

} // namespace fourclip::biblia
