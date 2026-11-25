#include "TransitionFallback.h"

namespace fourclip {

PlayableTransition PlayableTransition::of(const TransitionSpec &configured, const FileExists &exists)
{
    if (configured.kind != TransitionKind::Stinger)
        return {configured, Fallback::None};
    const TransitionSpec fade = TransitionSpec::of(TransitionKind::Fade, configured.durationMs);
    if (!configured.stinger.hasVideo())
        return {fade, Fallback::NoVideo};
    if (!exists(configured.stinger.videoPath))
        return {fade, Fallback::MissingVideo};
    return {configured, Fallback::None};
}

} // namespace fourclip
