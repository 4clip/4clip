#include "SignalTracker.h"

namespace fourclip {

InputSignal::Value SignalTracker::observe(quint64 frames, qint64 nowMs)
{
    if (frames < m_frames) {
        m_frames = 0;
        m_hadFrames = false;
        m_state = InputSignal::Connecting;
    }
    if (frames > m_frames) {
        m_hadFrames = true;
        m_lastFrameMs = nowMs;
        m_state = InputSignal::Live;
    } else if (m_hadFrames && nowMs - m_lastFrameMs >= LostAfterMs) {
        m_state = InputSignal::Lost;
    }
    m_frames = frames;
    return m_state;
}

} // namespace fourclip
