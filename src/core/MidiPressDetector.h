#pragma once

#include "MidiMessage.h"

#include <QHash>

#include <optional>

namespace fourclip {

// Decide quais bytes MIDI são "apertou o pad": nota ligada com velocidade > 0 e CC que passa
// da metade (de < 64 para ≥ 64). Soltar a nota, CC voltando e as outras mensagens (pitch bend,
// clock, aftertouch) não disparam nada. A passagem pela metade evita que um fader ou knob ligado
// a um atalho dispare a cada passo; botões que mandam 127/0 disparam uma vez por toque.
class MidiPressDetector
{
public:
    std::optional<MidiMessage> press(const MidiEvent &event);

private:
    std::optional<MidiMessage> controlPress(MidiMessage message, int value);

    // trigger do CC → estava acima da metade
    QHash<QString, bool> m_controlHigh;
};

} // namespace fourclip
