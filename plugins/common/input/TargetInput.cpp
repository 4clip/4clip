#include "TargetInput.h"

#include <algorithm>

namespace fourclip::plugincommon {

InputId targetInput(InputId requested, const QList<InputId> &onAir, const QList<InputId> &own)
{
    if (requested != NoInput)
        return own.contains(requested) ? requested : NoInput;
    const auto live = std::find_if(onAir.cbegin(), onAir.cend(), [&](InputId each) { return own.contains(each); });
    return live != onAir.cend() ? *live : own.value(0, NoInput);
}

} // namespace fourclip::plugincommon
