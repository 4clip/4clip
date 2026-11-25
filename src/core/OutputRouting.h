#pragma once

#include "OutputSettings.h"

#include <QList>
#include <QString>

#include <array>
#include <functional>

namespace fourclip {

// Um monitor ligado ao computador.
struct ScreenInfo
{
    QString id;   // estável entre execuções (nome + número de série); vai no preset
    QString name; // o que o sistema mostra ("DELL U2720Q")
    int width = 0;
    int height = 0;
    int refreshHz = 0;
    bool primary = false; // onde fica a janela principal do 4clip (o monitor do operador)

    bool operator==(const ScreenInfo &) const = default;
};

// Onde cada saída externa vai parar agora, já validada.
struct OutputPlacement
{
    enum class State {
        Off,          // desligada
        Fullscreen,   // tela cheia em `screen`
        Windowed,     // janela comum em `screen`
        Engine,       // produzida pelo motor (NDI, SDI, câmera virtual)
        Disconnected, // o monitor escolhido não está ligado
        ScreenInUse,  // outra saída já está em tela cheia nesse monitor (`conflictWith`)
        Unavailable,  // o motor não faz esse destino (ou essa fonte nele: multiview, tela preta)
    };

    State state = State::Off;
    int screen = -1;          // índice em `screens` (Fullscreen, Windowed)
    int conflictWith = 0;     // número da saída (1 a 4) que ficou com o monitor
    bool noSecondScreen = false; // "segundo monitor" pedido, mas só há um: abriu em janela

    bool operator==(const OutputPlacement &) const = default;
};

using OutputPlacements = std::array<OutputPlacement, ExternalOutputCount>;

// Regras de destino das saídas externas: um monitor recebe uma tela cheia só (a saída de
// número menor fica com ele), monitor desconectado não abre nada, "segundo monitor" escolhe
// o primeiro monitor livre que não é o do 4clip e, sem ele, abre em janela (para testar com
// um monitor só). O multiview é composto pelo 4clip numa janela; o motor não o produz.
class OutputRouting
{
public:
    using Availability = std::function<bool(OutputDestination::Kind)>;

    static OutputPlacements place(const ExternalOutputs &outputs, const QList<ScreenInfo> &screens,
                                  const Availability &engineSupports);

private:
    static OutputPlacement placeEngine(const ExternalOutput &output, const Availability &engineSupports);
    static int primaryScreen(const QList<ScreenInfo> &screens);
};

} // namespace fourclip
