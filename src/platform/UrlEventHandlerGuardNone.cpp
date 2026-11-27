#include "UrlEventHandlerGuard.h"

namespace fourclip {

// Só o macOS entrega links por Apple Event.
bool UrlEventHandlerGuard::restore()
{
    return false;
}

} // namespace fourclip
