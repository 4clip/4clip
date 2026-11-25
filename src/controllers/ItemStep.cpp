#include "ItemStep.h"

#include "InputModel.h"
#include "MediaController.h"
#include "PluginActions.h"

namespace fourclip::ItemStep {

namespace {

bool hasItems(const InputModel *inputs, InputId input)
{
    const Input *found = inputs->find(input);
    return found && (found->kind == InputKind::List || found->kind == InputKind::Slides);
}

void stepMedia(MediaController *media, InputId input, int delta)
{
    if (delta > 0)
        media->next(input);
    else
        media->previous(input);
}

} // namespace

void onInput(const Targets &targets, InputId input, int delta)
{
    if (targets.plugins && targets.plugins->step(input, delta))
        return;
    stepMedia(targets.media, input, delta);
}

void onAir(const Targets &targets, InputId program, int delta)
{
    PluginActions *plugins = targets.plugins;
    if (plugins && plugins->step(program, delta))
        return;
    if (!hasItems(targets.inputs, program) && plugins && plugins->step(NoInput, delta))
        return;
    stepMedia(targets.media, program, delta);
}

} // namespace fourclip::ItemStep
