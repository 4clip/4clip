#pragma once

#include "AudioMixes.h"

#include <functional>

namespace fourclip {

// A mixagem que vale de fato para uma saída (transmissão, gravação) que escolheu `chosen`: um bus
// desligado vira o Master. Os controladores de saída recebem isto pelo construtor (obrigatório),
// e o App liga às configurações de áudio (AudioSettingsController::effectiveMix).
using EffectiveMix = std::function<int(int chosen)>;

// Para quem compõe sem configurações de áudio (testes das saídas): a escolha vale se for uma
// mixagem válida, sem saber se o bus está ligado. Um host de verdade usa as configurações.
inline int keepChosenMix(int chosen)
{
    return AudioMixes::isValid(chosen) ? chosen : AudioMixes::Master;
}

} // namespace fourclip
