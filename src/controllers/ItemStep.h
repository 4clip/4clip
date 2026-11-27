#pragma once

#include "InputId.h"

namespace fourclip {

class InputModel;
class MediaController;
class PluginActions;

// Próximo / anterior / primeiro item: a regra das setas → / ← e da tecla Home, que a API
// (NextItem, PreviousItem, FirstItem) também segue. Um input de plugin que declara a ação
// (próxima, anterior, primeira) recebe a ação do plugin; Lista e Slides andam pelo
// MediaController. Sem estado: os controladores vêm em Targets.
namespace ItemStep {

enum class Move {
    Previous,
    Next,
    First, // "Reiniciar": volta ao começo
};

struct Targets
{
    const InputModel *inputs = nullptr;
    MediaController *media = nullptr;
    PluginActions *plugins = nullptr; // opcional
};

// O input pedido: a ação do plugin dele, senão o item da Lista ou dos Slides.
void onInput(const Targets &targets, InputId input, Move move);
// O que está no ar: o input do program (lista, slides ou plugin); se ele não tem itens, o
// input de plugin que estiver no ar (ex.: letra num overlay por cima da câmera).
void onAir(const Targets &targets, InputId program, Move move);

} // namespace ItemStep

} // namespace fourclip
