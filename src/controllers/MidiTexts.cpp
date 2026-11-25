#include "MidiTexts.h"

#include <QCoreApplication>

namespace fourclip::MidiTexts {

QString pad(const MidiMessage &message)
{
    if (message.kind == MidiMessage::Kind::Note)
        return QCoreApplication::translate("MidiTexts", "nota %1 (canal %2)")
            .arg(MidiMessage::noteName(message.number))
            .arg(message.channel);
    return QCoreApplication::translate("MidiTexts", "CC %1 (canal %2)").arg(message.number).arg(message.channel);
}

QString message(const MidiMessage &message)
{
    return QCoreApplication::translate("MidiTexts", "%1 · %2").arg(message.device, pad(message));
}

} // namespace fourclip::MidiTexts
