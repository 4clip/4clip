#pragma once

#include <QList>
#include <QString>

namespace take {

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
bool valid(int step);

} // namespace TourSteps
} // namespace take
