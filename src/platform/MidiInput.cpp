#include "MidiInput.h"

#include <QtGlobal>

#ifdef Q_OS_MACOS
#include "MacMidiInput.h"
#endif

namespace fourclip {

std::unique_ptr<MidiInput> makeSystemMidiInput()
{
    // Capturas e checagens não abrem aparelho nenhum (o mesmo interruptor do motor).
    if (qEnvironmentVariableIsSet("FOURCLIP_NO_DEVICES"))
        return std::make_unique<NullMidiInput>();
#ifdef Q_OS_MACOS
    return std::make_unique<MacMidiInput>();
#else
    return std::make_unique<NullMidiInput>();
#endif
}

} // namespace fourclip
