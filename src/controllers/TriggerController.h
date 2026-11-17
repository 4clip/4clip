#pragma once

#include "Input.h"

#include <QObject>

namespace take {

class InputModel;
class OutputController;
class OverlayController;
class SwitcherController;

// Gatilhos (aba Gatilhos): quando o program muda, executa as ações do input que saiu
// (Trigger::When::OffAir) e depois as do que entrou (OnAir), pelos controladores de
// overlay e de saídas. Não fala com o motor direto.
// Gatilhos com input inexistente ou canal fora de 0..OverlayChannelCount-1 são ignorados.
class TriggerController : public QObject
{
    Q_OBJECT

public:
    TriggerController(InputModel *inputs, SwitcherController *switcher, OverlayController *overlays,
                      OutputController *output, QObject *parent = nullptr);

    // Estado inicial ao abrir um projeto, sem executar gatilhos. Chamar antes de
    // SwitcherController::reset, para a troca de program da abertura não disparar nada.
    void reset(InputId program);

private:
    void onProgramChanged();
    void runTriggersOf(InputId input, Trigger::When when);
    void run(const Trigger &trigger);
    void showOverlay(int channel, InputId input);
    void clearOverlay(int channel);
    void setRecording(bool on);

    InputModel *m_inputs = nullptr;
    SwitcherController *m_switcher = nullptr;
    OverlayController *m_overlays = nullptr;
    OutputController *m_output = nullptr;
    InputId m_lastProgram = NoInput;
};

} // namespace take
