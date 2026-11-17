#include "LayerRules.h"

namespace take {
namespace LayerRules {

// TODO(aba Camadas): limite de MaxPerInput, input inexistente, o próprio input e ciclos
// (A tem B, B tem A). Cada regra com teste em tests/tst_layerrules.cpp.
QString validate(const Input &input, const QList<Input> &all)
{
    Q_UNUSED(input)
    Q_UNUSED(all)
    return {};
}

} // namespace LayerRules
} // namespace take
