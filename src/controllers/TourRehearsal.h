#pragma once

#include "InputId.h"
#include "InputKind.h"
#include "TourSteps.h"

#include <QObject>
#include <QVariantMap>

namespace fourclip {

class InputModel;
class InputsController;
class OverlayController;
class SwitcherController;
class TourCameras;

// Faz no preset de treino, de verdade, as ações dos passos do tour (câmera e título adicionados,
// câmera no preview e no program, título no Overlay 1). Atende o "Fazer por mim" do cartão (uma
// ação) e o desenvolvimento (--open=tour:<passo>, capturas: as ações antes de um passo). Usa os
// mesmos controladores que a tela; o TourProgress vê as ações como veria as do operador. A câmera
// e o título usados são os primeiros da grade, tenha o operador ou o 4clip os adicionado. Sem
// câmera ligada (TourCameras), a captura de tela faz o papel da câmera, como no diálogo.
class TourRehearsal : public QObject
{
    Q_OBJECT

public:
    struct Parts
    {
        InputsController *inputs = nullptr;
        SwitcherController *switcher = nullptr;
        OverlayController *overlays = nullptr;
        const InputModel *model = nullptr;
        const TourCameras *cameras = nullptr;
    };

    explicit TourRehearsal(Parts parts, QObject *parent = nullptr);

    // Logo depois de o tour começar (preset de treino vazio): as ações antes de `step`.
    void playBefore(TourSteps::Step step);
    // A ação de um passo ("Fazer por mim"). Passo de informação: nada. Sem a câmera ou o título
    // na grade (o operador apagou), adiciona um antes.
    void play(TourSteps::Step step);
    // Se play(step) consegue fazer a ação agora: com uma transição em andamento (inclusive a T-bar
    // parada no meio) o switcher recusa o preview e o CUT completaria a troca errada.
    bool canPlay(TourSteps::Step step) const;

signals:
    // canPlay pode ter mudado (começou ou terminou uma transição).
    void readinessChanged();

private:
    InputId addSample(InputKind::Value kind, const QVariantMap &filled);
    InputId addCamera();
    QVariantMap sampleScreen() const;
    void cameraToPreview();
    void cameraToProgram();
    void titleToOverlay();
    InputId firstCamera();
    InputId firstTitle();
    QVariantMap sampleTitle() const;

    Parts m_parts;
};

} // namespace fourclip
