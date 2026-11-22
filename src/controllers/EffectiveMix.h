#pragma once

#include "AudioMixes.h"

#include <functional>

namespace take {

// A mixagem que vale de fato para uma saída (transmissão, gravação) que escolheu `chosen`: um bus
// desligado vira o Master. Os controladores de saída recebem isto pelo construtor e o App liga às
// configurações de áudio (AudioSettings::effectiveMix).
using EffectiveMix = std::function<int(int chosen)>;

// Sem resolvedor (testes, telas sem áudio): a escolha vale se for uma mixagem válida.
inline int resolveMix(const EffectiveMix &effectiveMix, int chosen)
{
    if (effectiveMix)
        return effectiveMix(chosen);
    return AudioMixes::isValid(chosen) ? chosen : AudioMixes::Master;
}

} // namespace take
