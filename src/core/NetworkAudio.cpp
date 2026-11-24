#include "NetworkAudio.h"

#include "NdiSource.h"
#include "StreamSource.h"

namespace airo::NetworkAudio {

bool received(const Input &input)
{
    switch (input.kind) {
    case InputKind::Stream: return StreamSource::fromSettings(input.settings).receiveAudio;
    case InputKind::Network: return NdiSource::fromSettings(input.settings).receiveAudio;
    default: return true;
    }
}

} // namespace airo::NetworkAudio
