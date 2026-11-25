#include "MidiMessage.h"

#include <QStringList>

#include <array>

namespace fourclip {

namespace {

const QString TriggerPrefix = QStringLiteral("midi:");
const QString NoteKind = QStringLiteral("note");
const QString ControlKind = QStringLiteral("cc");
constexpr int ChannelCount = 16;
constexpr int MaxDataValue = 127;
constexpr int NotesPerOctave = 12;
constexpr int OctaveOfNoteZero = -2; // nota 0 = C-2, para o dó central (60) cair em C3
// prefixo, tipo, canal, número e aparelho (que pode ter ":" no nome: vai por último)
constexpr int TriggerFields = 5;

const std::array<QLatin1String, NotesPerOctave> NoteLetters{{
    QLatin1String("C"), QLatin1String("C#"), QLatin1String("D"), QLatin1String("D#"),
    QLatin1String("E"), QLatin1String("F"), QLatin1String("F#"), QLatin1String("G"),
    QLatin1String("G#"), QLatin1String("A"), QLatin1String("A#"), QLatin1String("B"),
}};

bool inRange(int value, int low, int high)
{
    return value >= low && value <= high;
}

} // namespace

QString MidiMessage::toTrigger() const
{
    return QStringLiteral("%1%2:%3:%4:%5")
        .arg(TriggerPrefix, kind == Kind::Note ? NoteKind : ControlKind)
        .arg(channel)
        .arg(number)
        .arg(device);
}

std::optional<MidiMessage> MidiMessage::fromTrigger(const QString &trigger)
{
    if (!isTrigger(trigger))
        return std::nullopt;
    const QStringList parts = trigger.split(QLatin1Char(':'));
    if (parts.size() < TriggerFields)
        return std::nullopt;
    MidiMessage message;
    if (parts.at(1) != NoteKind && parts.at(1) != ControlKind)
        return std::nullopt;
    message.kind = parts.at(1) == NoteKind ? Kind::Note : Kind::ControlChange;
    bool channelOk = false;
    bool numberOk = false;
    message.channel = parts.at(2).toInt(&channelOk);
    message.number = parts.at(3).toInt(&numberOk);
    message.device = parts.mid(TriggerFields - 1).join(QLatin1Char(':'));
    if (!channelOk || !numberOk || !inRange(message.channel, 1, ChannelCount)
        || !inRange(message.number, 0, MaxDataValue) || message.device.isEmpty())
        return std::nullopt;
    return message;
}

bool MidiMessage::isTrigger(const QString &trigger)
{
    return trigger.startsWith(TriggerPrefix);
}

QString MidiMessage::noteName(int number)
{
    if (!inRange(number, 0, MaxDataValue))
        return {};
    return NoteLetters.at(std::size_t(number % NotesPerOctave)) + QString::number(number / NotesPerOctave + OctaveOfNoteZero);
}

} // namespace fourclip
