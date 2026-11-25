#include "ProgramScreenOutput.h"

namespace fourclip {

int ProgramScreenOutput::find(const ExternalOutputs &outputs)
{
    for (int i = 0; i < ExternalOutputCount; ++i) {
        if (outputs[i].destination.usesWindow() && outputs[i].source.kind == OutputSource::Kind::Program)
            return i;
    }
    return -1;
}

bool ProgramScreenOutput::isOn(const ExternalOutputs &outputs)
{
    const int index = find(outputs);
    return index >= 0 && outputs[index].active;
}

ExternalOutputs ProgramScreenOutput::switched(const ExternalOutputs &outputs, bool on)
{
    ExternalOutputs result = outputs;
    const int index = find(outputs);
    if (index >= 0) {
        result[index].active = on;
    } else if (const int free = firstFree(outputs); on && free >= 0) {
        result[free] = {OutputSource::program(), {OutputDestination::Kind::AutoScreen, {}}, true};
    }
    return result;
}

// Uma saída desligada que já vai para um monitor ou janela primeiro: assim o NDI ou a câmera
// virtual que o operador configurou continua como estava.
int ProgramScreenOutput::firstFree(const ExternalOutputs &outputs)
{
    int anyFree = -1;
    for (int i = 0; i < ExternalOutputCount; ++i) {
        if (outputs[i].active)
            continue;
        if (outputs[i].destination.usesWindow())
            return i;
        if (anyFree < 0)
            anyFree = i;
    }
    return anyFree;
}

} // namespace fourclip
