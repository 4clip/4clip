#include "ObsVideoReset.h"

#include "Logging.h"
#include "ObsProgramEncoders.h"
#include "ObsReplayBuffer.h"
#include "ObsRuntime.h"
#include "VideoFormats.h"

#include <QCoreApplication>

#include <obs.h>

#include <utility>

namespace fourclip {

ObsVideoReset::ObsVideoReset(Parts parts)
    : m_parts(std::move(parts))
{
}

bool ObsVideoReset::locked() const
{
    return m_parts.outputsActive();
}

bool ObsVideoReset::apply(const VideoFormat &format, VideoFormat *current, QString *error)
{
    if (VideoFormats::same(format, *current))
        return true;
    if (locked()) {
        *error = QCoreApplication::translate("ObsEngine", "O formato não muda com gravação ou transmissão ativa.");
        return false;
    }
    bool applied = false;
    m_parts.replay.whileStopped([&] { applied = reset(format, *current, error); });
    if (applied)
        *current = format;
    return applied;
}

bool ObsVideoReset::reset(const VideoFormat &format, const VideoFormat &current, QString *error)
{
    // Uma saída ainda começando ou parando também deixa o vídeo ativo: obs_reset_video recusaria.
    if (obs_video_active()) {
        *error = QCoreApplication::translate("ObsEngine", "O formato não muda com gravação ou transmissão ativa.");
        return false;
    }
    m_parts.encoders.forgetVideo(); // o vídeo antigo some; os encoders guardados apontam para ele
    if (m_parts.runtime.resetVideo(format, error))
        return true;
    restore(current);
    return false;
}

// obs_reset_video solta o vídeo antes de iniciar o novo: se o novo falhou, o program ficaria
// parado. Volta ao formato que funcionava.
void ObsVideoReset::restore(const VideoFormat &current)
{
    QString error;
    if (!m_parts.runtime.resetVideo(current, &error))
        qCCritical(lcEngine).noquote() << "Vídeo da libobs não voltou ao formato anterior:" << error;
}

} // namespace fourclip
