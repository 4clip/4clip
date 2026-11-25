#include "MidiPressDetector.h"

namespace fourclip {

namespace {

constexpr std::uint8_t StatusTypeMask = 0xF0;
constexpr std::uint8_t ChannelMask = 0x0F;
constexpr std::uint8_t DataMask = 0x7F;
constexpr std::uint8_t NoteOnStatus = 0x90;
constexpr std::uint8_t ControlChangeStatus = 0xB0;
constexpr int ControlHalfway = 64;

} // namespace

std::optional<MidiMessage> MidiPressDetector::press(const MidiEvent &event)
{
    const std::uint8_t type = event.status & StatusTypeMask;
    if (type != NoteOnStatus && type != ControlChangeStatus)
        return std::nullopt;
    MidiMessage message;
    message.device = event.device;
    message.channel = (event.status & ChannelMask) + 1;
    message.number = event.data1 & DataMask;
    const int value = event.data2 & DataMask;
    if (type == ControlChangeStatus) {
        message.kind = MidiMessage::Kind::ControlChange;
        return controlPress(message, value);
    }
    // Nota ligada com velocidade 0 é o mesmo que nota desligada (running status).
    if (value == 0)
        return std::nullopt;
    return message;
}

std::optional<MidiMessage> MidiPressDetector::controlPress(MidiMessage message, int value)
{
    const bool high = value >= ControlHalfway;
    bool &wasHigh = m_controlHigh[message.toTrigger()];
    const bool crossedUp = high && !wasHigh;
    wasHigh = high;
    if (!crossedUp)
        return std::nullopt;
    return message;
}

} // namespace fourclip
