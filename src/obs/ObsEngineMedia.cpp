// Mídias (vídeo, lista) dos inputs e da prévia do "Adicionar input": posição e comandos.

#include "ObsEngineParts.h"

namespace fourclip {

void ObsEngine::publishMedia()
{
    auto sources = m_obs->scenes.mediaSources();
    // A mídia do rascunho vai com a chave da prévia: o InputModel a ignora (não é input) e o
    // DraftPreviewController a lê. Ao soltar a prévia, o monitor avisa "sem mídia" uma vez.
    if (obs_source_t *draft = m_obs->draft.mediaSource())
        sources.emplace_back(DraftThumbnailKey, draft);
    for (const ObsMediaMonitor::Report &report : m_obs->media.poll(sources))
        emit mediaStatusChanged(report.input, report.positionMs, report.durationMs, int(report.state));
    publishSignals();
}

void ObsEngine::mediaCommand(InputId input, MediaCommand command)
{
    if (obs_source_t *source = mediaSourceOf(input))
        ObsMediaMonitor::command(source, command);
}

void ObsEngine::seekMedia(InputId input, int positionMs)
{
    if (obs_source_t *source = mediaSourceOf(input))
        ObsMediaMonitor::seek(source, positionMs);
}

void ObsEngine::setMediaLooping(InputId input, bool looping)
{
    m_obs->scenes.setMediaLooping(input, looping);
}

obs_source_t *ObsEngine::mediaSourceOf(InputId input) const
{
    if (input == DraftThumbnailKey)
        return m_obs->draft.mediaSource();
    return m_obs->scenes.mediaSource(input);
}

} // namespace fourclip
