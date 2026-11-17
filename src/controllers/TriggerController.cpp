#include "TriggerController.h"

#include "InputModel.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "SwitcherController.h"

namespace take {

TriggerController::TriggerController(InputModel *inputs, SwitcherController *switcher, OverlayController *overlays,
                                     OutputController *output, QObject *parent)
    : QObject(parent)
    , m_inputs(inputs)
    , m_switcher(switcher)
    , m_overlays(overlays)
    , m_output(output)
    , m_lastProgram(switcher->programId())
{
    Q_ASSERT(inputs && switcher && overlays && output);
    connect(switcher, &SwitcherController::programIdChanged, this, &TriggerController::onProgramChanged);
}

// TODO(aba Gatilhos): executar OffAir do input que saiu e OnAir do que entrou, com testes em
// tests/tst_triggercontroller.cpp.
void TriggerController::onProgramChanged()
{
    m_lastProgram = m_switcher->programId();
}

} // namespace take
