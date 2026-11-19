#include "TourSteps.h"

#include <array>

namespace take {
namespace TourSteps {

namespace {

struct Row
{
    Kind kind;
    const char *target;
};

// Os alvos de mandar ao preview e de ligar o overlay são a grade: é nela que o operador clica
// (no cartão da câmera; no botão 1 do cartão do título).
constexpr std::array<Row, Count> Table{{
    {Kind::Info, ""},
    {Kind::Action, "addInput"},
    {Kind::Action, "inputGrid"},
    {Kind::Action, "inputGrid"},
    {Kind::Action, "transitions"},
    {Kind::Info, "program"},
    {Kind::Action, "inputGrid"},
    {Kind::Info, "outputs"},
    {Kind::Final, ""},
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

QList<Step> implied(Step step)
{
    if (step == CameraToProgram)
        return {CameraToPreview};
    return {};
}

} // namespace TourSteps
} // namespace take
