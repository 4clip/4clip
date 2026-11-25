#pragma once

#include "InputKind.h"

#include <QList>
#include <QString>

namespace fourclip {

// Os passos do tour do primeiro evento (design/mockup/OnboardingTour), na ordem. Aqui fica o
// que cada passo espera e para onde ele aponta; os textos ficam no QML (TourCard), que troca
// de idioma ao vivo. Passo novo: um valor no enum e uma linha na tabela do .cpp.
namespace TourSteps {

enum Step {
    Intro,
    AddCamera,
    AddTitle,
    CameraToPreview,
    CameraToProgram,
    ProgramInfo,
    TitleOverlay,
    RecordAndStream,
    Finish,
};

constexpr int Count = Finish + 1;

// Informação ("Entendi"), ação feita de verdade na tela (o tour avança sozinho) ou o fim.
enum class Kind { Info, Action, Final };

Kind kind(Step step);
// Nome do TourTarget destacado na tela; vazio: cartão no centro, sem recorte.
QString target(Step step);
// Ações que este passo também cumpre: pôr a câmera no ar já passou pelo preview.
QList<Step> implied(Step step);
bool isAction(Step step);

// Se há câmera ligada ao computador (TourCameras). Sem nenhuma, a captura de tela faz o papel
// da câmera no tour: o diálogo pede ela, o progresso aceita e o "Fazer por mim" a adiciona.
enum class Cameras { Connected, Missing };

// Os tipos que valem como "a câmera" do tour, na ordem de preferência. A câmera vale sempre;
// a captura de tela, só sem câmera ligada (quem tem câmera e mexe numa tela não avança).
QList<InputKind::Value> cameraKinds(Cameras cameras);
bool countsAsCamera(InputKind::Value kind, Cameras cameras);
// O tipo que o tour pede (e adiciona no "Fazer por mim") para fazer o papel da câmera.
InputKind::Value cameraKind(Cameras cameras);

// Passo sem tipo sugerido para o diálogo "Adicionar input" (o passo não usa o diálogo).
constexpr int NoSuggestedKind = -1;
// O tipo (InputKind::Value) em que o diálogo "Adicionar input" abre neste passo e que ele pede:
// a câmera vira a captura de tela sem câmera ligada.
int suggestedKind(Step step, Cameras cameras);
// Se o input adicionado neste passo vai direto ao preview. Falso no do título: a câmera
// continua no preview e o CUT do passo seguinte a põe no ar.
bool newToPreview(Step step);
bool valid(int step);

} // namespace TourSteps
} // namespace fourclip
