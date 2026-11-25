#pragma once

#include "InputId.h"

#include <QList>

namespace fourclip::plugincommon {

// Em qual input do plugin uma ação (atalho, gatilho, API) age, a mesma regra para todos os
// plugins que vêm com o 4clip: o input pedido, se for do plugin (outro: NoInput); sem input
// pedido, o primeiro do plugin no ar (`onAir`, do mais importante ao menos, como
// PluginHost::inputsOnAir); senão o primeiro do plugin na grade (`own`, na ordem da grade).
InputId targetInput(InputId requested, const QList<InputId> &onAir, const QList<InputId> &own);

} // namespace fourclip::plugincommon
