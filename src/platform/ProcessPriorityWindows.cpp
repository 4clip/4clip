#include "ProcessPriority.h"

#include "Logging.h"

// Ainda não compilado nem testado aqui: o desenvolvimento é no macOS (como os outros Windows*.cpp).
#include <windows.h>

// SDKs anteriores ao do Windows 11 não têm a constante; o valor é o da documentação.
#ifndef PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION
#define PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION 0x4
#endif

namespace fourclip::ProcessPriority {

namespace {

// Os mecanismos de `mask` ficam sob controle do 4clip (ControlMask) e desligados (StateMask 0).
bool disableThrottling(ULONG mask)
{
    PROCESS_POWER_THROTTLING_STATE state{};
    state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    state.ControlMask = mask;
    state.StateMask = 0;
    return SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &state, sizeof(state)) != FALSE;
}

} // namespace

void keepFullSpeed()
{
    if (disableThrottling(PROCESS_POWER_THROTTLING_EXECUTION_SPEED | PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION))
        return;
    // Windows 10 não conhece o bit do timer e recusa o pedido inteiro: só a velocidade.
    if (!disableThrottling(PROCESS_POWER_THROTTLING_EXECUTION_SPEED))
        qCWarning(lcApp) << "O Windows não aceitou desligar a economia de energia do 4clip; erro" << GetLastError();
}

void raiseCurrentThread()
{
    if (!SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL))
        qCWarning(lcEngine) << "O Windows não aceitou subir a prioridade da thread de vídeo; erro" << GetLastError();
}

} // namespace fourclip::ProcessPriority
