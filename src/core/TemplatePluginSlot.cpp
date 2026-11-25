#include "TemplatePluginSlot.h"

#include "PluginInput.h"

#include <algorithm>

namespace fourclip {
namespace TemplatePluginSlots {

namespace {

// O substituto vira input de plugin: o texto e a fonte do título saem, o resto fica.
void occupy(Input &input, const TemplatePluginSlot &slot)
{
    input.kind = InputKind::Plugin;
    input.settings = PluginInput::settingsFor(slot.plugin, slot.type, slot.state);
    input.slide = {};
    input.secret.clear();
    if (!slot.detail.isEmpty())
        input.detail = slot.detail;
}

} // namespace

void apply(Project &project, const QList<TemplatePluginSlot> &pluginSlots, const IsActive &isActive)
{
    if (!isActive)
        return;
    for (const TemplatePluginSlot &slot : pluginSlots) {
        if (slot.plugin.isEmpty() || slot.type.isEmpty() || !isActive(slot.plugin))
            continue;
        const auto placeholder = std::find_if(project.inputs.begin(), project.inputs.end(),
                                              [&](const Input &input) { return input.id == slot.placeholder; });
        if (placeholder != project.inputs.end())
            occupy(*placeholder, slot);
    }
}

} // namespace TemplatePluginSlots
} // namespace fourclip
