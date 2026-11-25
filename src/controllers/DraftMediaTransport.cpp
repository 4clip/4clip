#include "DraftMediaTransport.h"

#include "MediaTime.h"

#include <algorithm>

namespace fourclip {

DraftMediaTransport::DraftMediaTransport(Engine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
    Q_ASSERT(engine);
    connect(engine, &Engine::mediaStatusChanged, this, &DraftMediaTransport::onStatus);
}

double DraftMediaTransport::progress() const
{
    if (!hasDuration())
        return 0.0;
    return std::clamp(double(m_media.positionMs) / m_media.durationMs, 0.0, 1.0);
}

QString DraftMediaTransport::elapsedText() const
{
    return hasDuration() ? MediaTime::format(std::min(m_media.positionMs, m_media.durationMs)) : QString();
}

QString DraftMediaTransport::durationText() const
{
    return hasDuration() ? MediaTime::format(m_media.durationMs) : QString();
}

void DraftMediaTransport::playPause()
{
    if (ready() && m_engine)
        m_engine->mediaCommand(DraftThumbnailKey, MediaCommand::PlayPause);
}

void DraftMediaTransport::restart()
{
    if (!ready() || !m_engine)
        return;
    if (playing())
        m_engine->mediaCommand(DraftThumbnailKey, MediaCommand::PlayPause);
    m_engine->seekMedia(DraftThumbnailKey, 0);
}

void DraftMediaTransport::attach()
{
    m_attached = true;
    setMedia({});
}

void DraftMediaTransport::detach()
{
    m_attached = false;
    setMedia({});
}

void DraftMediaTransport::setShown(bool shown)
{
    if (m_shown == shown)
        return;
    const bool wasReady = ready();
    m_shown = shown;
    if (ready() != wasReady)
        emit changed();
}

void DraftMediaTransport::onStatus(int input, int positionMs, int durationMs, int state)
{
    if (input == DraftThumbnailKey && m_attached)
        setMedia({positionMs, durationMs, MediaState(state)});
}

void DraftMediaTransport::setMedia(const Media &media)
{
    if (m_media == media)
        return;
    m_media = media;
    emit changed();
}

} // namespace fourclip
