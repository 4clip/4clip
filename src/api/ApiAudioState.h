#pragma once

#include "ApiTargets.h"

#include <QJsonObject>

namespace fourclip {

// O áudio no state e no evento "audio" da API: canais do mixer (número, nome, volume, mudo,
// buses) e os buses A–E (nome, ativo). Os níveis dos medidores ficam de fora: mudam o tempo todo.
namespace ApiAudioState {

// {channels: [{number, name, master, volume, volumeDb, muted, buses}], buses: [{bus, name, active}]};
// vazio sem o mixer.
QJsonObject data(const ApiAudioTargets &targets);

} // namespace ApiAudioState

} // namespace fourclip
