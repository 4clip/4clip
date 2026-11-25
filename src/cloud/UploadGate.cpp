#include "UploadGate.h"

namespace fourclip {

UploadGate::UploadGate(QObject *parent)
    : QObject(parent)
{ }

template <typename Apply>
void UploadGate::change(Apply apply)
{
    const Reason before = reason();
    apply();
    if (reason() != before)
        emit changed();
}

UploadGate::Reason UploadGate::reason() const
{
    if (!m_enabled)
        return Reason::Disabled;
    if (m_paused)
        return Reason::Paused;
    if (m_streaming && m_onlyWhenNotStreaming)
        return Reason::Streaming;
    return Reason::None;
}

void UploadGate::setEnabled(bool enabled)
{
    change([&] { m_enabled = enabled; });
}

void UploadGate::setStreaming(bool streaming)
{
    change([&] { m_streaming = streaming; });
}

void UploadGate::setOnlyWhenNotStreaming(bool only)
{
    change([&] { m_onlyWhenNotStreaming = only; });
}

void UploadGate::setPaused(bool paused)
{
    change([&] { m_paused = paused; });
}

} // namespace fourclip
