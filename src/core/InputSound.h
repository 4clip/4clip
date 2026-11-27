#pragma once

#include "Input.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// "Som no ar" de um input: a regra única que cartão, faixa do mixer e cabeçalho mostram (o QML
// nunca deduz). Vermelho = o som sai no Master.
namespace InputSound {
Q_NAMESPACE
QML_ELEMENT

enum State {
    OnAir,  // sem mudo, com volume, e: "Sempre ligado" com som, ou "Segue o vídeo" no program ou num overlay
    Held,   // tocando ou com sinal, mas o som não sai ("Segue o vídeo" fora do ar)
    Muted,  // mudo
    Silent, // parado ou sem sinal
};
Q_ENUM_NS(State)

// Onde o input está agora. No program e num overlay ao mesmo tempo é a mesma fonte: conta uma vez.
struct Context
{
    bool inProgram = false;
    bool inOverlay = false;
    bool hasSound = false; // alguma fonte do input está soando (medidor do motor)
};

State state(const Input &input, const Context &context);

// O caso perigoso: o som sai e o vídeo não está no program (overlay ou "Sempre ligado").
bool isOffScreen(State state, const Context &context);

} // namespace InputSound

} // namespace fourclip
