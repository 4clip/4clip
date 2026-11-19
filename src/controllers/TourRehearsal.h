#pragma once

#include "InputId.h"
#include "InputKind.h"
#include "TourSteps.h"

#include <QObject>
#include <QVariantMap>

namespace take {

class InputsController;
class OverlayController;
class SwitcherController;

// Desenvolvimento (--open=tour:<passo>, capturas): faz no preset de treino, de verdade, as ações
// dos passos anteriores a um passo (câmera e título adicionados, câmera no preview e no program,
// título no Overlay 1), para ele aparecer como o operador o veria no meio do tour. Usa os mesmos
// controladores que a tela; o TourProgress vê as ações como veria as do operador.
class TourRehearsal : public QObject
{
    Q_OBJECT

public:
    struct Parts
    {
        InputsController *inputs = nullptr;
        SwitcherController *switcher = nullptr;
        OverlayController *overlays = nullptr;
    };

    explicit TourRehearsal(Parts parts, QObject *parent = nullptr);

    // Logo depois de o tour começar (preset de treino vazio): as ações antes de `step`.
    void playBefore(TourSteps::Step step);

private:
    void play(TourSteps::Step step);
    InputId addSample(InputKind::Value kind, const QVariantMap &filled);

    Parts m_parts;
    InputId m_camera = NoInput;
    InputId m_title = NoInput;
};

} // namespace take
