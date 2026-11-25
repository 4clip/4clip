#pragma once

#include "MidiMessage.h"

#include <QString>

namespace fourclip::MidiTexts {

// Como mostrar a entrada MIDI de um atalho, no idioma atual.
// Só o pad: "nota C3 (canal 1)", "CC 48 (canal 1)".
QString pad(const MidiMessage &message);
// Com o aparelho: "APC mini mk2 · nota C3 (canal 1)".
QString message(const MidiMessage &message);

} // namespace fourclip::MidiTexts
