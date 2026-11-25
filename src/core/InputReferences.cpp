#include "InputReferences.h"

namespace fourclip {
namespace InputReferences {

bool forget(Input &input, InputId removed)
{
    const qsizetype layers = input.layers.removeIf([removed](const InputLayer &layer) {
        return layer.input == removed;
    });
    const qsizetype triggers = input.triggers.removeIf([removed](const Trigger &trigger) {
        return trigger.action == Trigger::Action::OverlayIn && trigger.input == removed;
    });
    return layers > 0 || triggers > 0;
}

} // namespace InputReferences
} // namespace fourclip
