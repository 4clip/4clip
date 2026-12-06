#include "ObsFrameDropLog.h"

#include "Logging.h"

#include <obs.h>

namespace fourclip {

void ObsFrameDropLog::poll()
{
    video_t *video = obs_get_video();
    const uint32_t lagged = obs_get_lagged_frames();
    const uint32_t skipped = video ? video_output_get_skipped_frames(video) : 0;
    // Contadores que voltam (troca do formato de vídeo recria a saída) recomeçam a conta.
    if (m_started && lagged >= m_lagged && skipped >= m_skipped && (lagged > m_lagged || skipped > m_skipped)) {
        qCWarning(lcEngine).noquote() << QStringLiteral("Vídeo perdeu quadros no último segundo: %1 atrasados no "
                                                        "render, %2 pulados na saída")
                                             .arg(lagged - m_lagged)
                                             .arg(skipped - m_skipped);
    }
    m_started = true;
    m_lagged = lagged;
    m_skipped = skipped;
}

} // namespace fourclip
