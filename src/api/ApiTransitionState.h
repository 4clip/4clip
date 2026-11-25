#pragma once

#include <QJsonObject>

namespace fourclip {

class TransitionsController;

// Os 4 botões de transição no state e no evento "transitions" da API.
namespace ApiTransitionState {

// {transitions: [{number, name, kind, durationMs}]} na ordem do painel (number 1 = o padrão do
// Quick Play). name é o que Transition e os atalhos aceitam ("Stinger 2"); durationMs é 0 no Cut
// e, no Stinger, a configurada (o tempo real vem do vídeo). Vazio sem o controlador.
QJsonObject data(const TransitionsController *transitions);

} // namespace ApiTransitionState

} // namespace fourclip
