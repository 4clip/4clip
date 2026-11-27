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

void moveMedia(MediaController *media, InputId input, Move move)
{
    switch (move) {
    case Move::Previous: media->previous(input); return;
    case Move::Next: media->next(input); return;
    case Move::First: media->first(input); return;
    }
}

// NoInput: o input do plugin que está no ar.
bool movePlugin(PluginActions *plugins, InputId input, Move move)
{
    if (!plugins)
        return false;
    return move == Move::First ? plugins->first(input) : plugins->step(input, move == Move::Next ? +1 : -1);
}

} // namespace

void onInput(const Targets &targets, InputId input, Move move)
{
    if (movePlugin(targets.plugins, input, move))
        return;
    moveMedia(targets.media, input, move);
}

void onAir(const Targets &targets, InputId program, Move move)
{
    if (movePlugin(targets.plugins, program, move))
        return;
    if (!hasItems(targets.inputs, program) && movePlugin(targets.plugins, NoInput, move))
        return;
    moveMedia(targets.media, program, move);
}

} // namespace fourclip::ItemStep
