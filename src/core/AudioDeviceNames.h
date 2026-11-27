#pragma once

#include <QString>

namespace fourclip::AudioDeviceNames {

// O aparelho é o do próprio computador (microfone ou alto-falantes embutidos)? Os sistemas não
// dizem o tipo de conexão de um jeito comum às três plataformas; o nome diz ("MacBook Pro
// Microphone", "Alto-falantes do MacBook", "Built-in", "Realtek"...).
bool looksBuiltIn(const QString &name);

} // namespace fourclip::AudioDeviceNames
