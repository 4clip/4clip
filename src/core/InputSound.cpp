#include "InputSound.h"

#include "AudioMixes.h"

namespace fourclip::InputSound {

State state(const Input &input, const Context &context)
{
    if (input.muted)
        return Muted;
    // Faixa no mínimo do fader: o som não chega ao Master.
    const bool audible = input.audio.volumeDb > AudioVolume::MinDb;
    const bool released = input.audio.mode == InputAudio::Mode::AlwaysOn ? context.hasSound
                                                                         : context.inProgram || context.inOverlay;
    if (audible && released)
        return OnAir;
    return context.hasSound ? Held : Silent;
}

bool isOffScreen(State state, const Context &context)
{
    return state == OnAir && !context.inProgram;
}

} // namespace fourclip::InputSound
