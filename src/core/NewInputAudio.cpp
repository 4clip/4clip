#include "NewInputAudio.h"

#include "Input.h"

namespace fourclip {

void NewInputAudio::applyTo(Input &input) const
{
    if (muteCameras && isCameraFeed(input.kind))
        input.muted = true;
}

bool NewInputAudio::isCameraFeed(InputKind::Value kind)
{
    return kind == InputKind::Camera || kind == InputKind::Network;
}

} // namespace fourclip
