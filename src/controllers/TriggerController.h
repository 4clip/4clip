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
class TriggerController : public QObject
{
    Q_OBJECT

public:
    TriggerController(InputModel *inputs, SwitcherController *switcher, OverlayController *overlays,
                      OutputController *output, QObject *parent = nullptr);

private:
    void onProgramChanged();

    InputModel *m_inputs = nullptr;
    SwitcherController *m_switcher = nullptr;
    OverlayController *m_overlays = nullptr;
    OutputController *m_output = nullptr;
    InputId m_lastProgram = NoInput;
};

} // namespace take
