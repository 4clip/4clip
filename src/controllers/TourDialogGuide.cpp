#include "TourDialogGuide.h"

#include "InputDraft.h"

namespace fourclip {
namespace TourDialogGuide {

namespace {

Hint nextHint(const QVariantMap &draft, InputKind::Value kind)
{
    if (draft.isEmpty())
        return ChooseKind;
    const Input input = InputDraft::toInput(draft, NoInput);
    if (input.kind != kind)
        return ChooseKind;
    if (!InputDraft::validateSource(input).isEmpty())
        return FillSource;
    if (!InputDraft::validate(input).isEmpty())
        return NameInput;
    return Confirm;
}

} // namespace

Guide forAddInput(TourSteps::Step step, const QVariantMap &draft, TourSteps::Cameras cameras)
{
    if (!TourSteps::valid(step))
        return {};
    const int kind = TourSteps::suggestedKind(step, cameras);
    if (kind == TourSteps::NoSuggestedKind)
        return {};
    const auto value = InputKind::Value(kind);
    return {nextHint(draft, value), value};
}

} // namespace TourDialogGuide
} // namespace fourclip
