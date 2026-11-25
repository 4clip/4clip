#include "TourSteps.h"

#include <array>

namespace fourclip {
namespace TourSteps {

namespace {

struct Row
{
    Kind kind;
    const char *target;
    int suggestedKind;
    bool newToPreview;
};

// Os alvos de mandar ao preview e de ligar o overlay são a grade: é nela que o operador clica
// (no cartão da câmera; no botão 1 do cartão do título). O do título é só o cartão "Adicionar
// input" da grade, que abre o diálogo já no tipo Título e sem mandar o título ao preview.
constexpr std::array<Row, Count> Table{{
    {Kind::Info, "", NoSuggestedKind, true},
    {Kind::Action, "addInput", InputKind::Camera, true},
    {Kind::Action, "addCard", InputKind::Title, false},
    {Kind::Action, "inputGrid", NoSuggestedKind, true},
    {Kind::Action, "transitions", NoSuggestedKind, true},
    {Kind::Info, "program", NoSuggestedKind, true},
    {Kind::Action, "inputGrid", NoSuggestedKind, true},
    {Kind::Info, "outputs", NoSuggestedKind, true},
    {Kind::Final, "", NoSuggestedKind, true},
}};

} // namespace

bool valid(int step)
{
    return step >= 0 && step < Count;
}

Kind kind(Step step)
{
    return Table[step].kind;
}

QString target(Step step)
{
    return QString::fromLatin1(Table[step].target);
}

bool isAction(Step step)
{
    return kind(step) == Kind::Action;
}

QList<InputKind::Value> cameraKinds(Cameras cameras)
{
    if (cameras == Cameras::Missing)
        return {InputKind::Camera, InputKind::Screen};
    return {InputKind::Camera};
}

bool countsAsCamera(InputKind::Value kind, Cameras cameras)
{
    return cameraKinds(cameras).contains(kind);
}

InputKind::Value cameraKind(Cameras cameras)
{
    return cameras == Cameras::Missing ? InputKind::Screen : InputKind::Camera;
}

int suggestedKind(Step step, Cameras cameras)
{
    const int kind = Table[step].suggestedKind;
    return kind == InputKind::Camera ? int(cameraKind(cameras)) : kind;
}

bool newToPreview(Step step)
{
    return Table[step].newToPreview;
}

QList<Step> implied(Step step)
{
    if (step == CameraToProgram)
        return {CameraToPreview};
    return {};
}

} // namespace TourSteps
} // namespace fourclip
