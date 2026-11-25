#pragma once

#include <QString>

#include <cstdint>
#include <optional>

namespace fourclip {

// Bytes de uma mensagem MIDI 1.0 de canal, como chegam do aparelho (status, dado 1, dado 2).
struct MidiEvent
{
    QString device;
    std::uint8_t status = 0;
    std::uint8_t data1 = 0;
    std::uint8_t data2 = 0;
};

// Um pad, tecla ou botão de um controlador MIDI: aparelho, canal (1–16) e nota ou CC (0–127).
// Vira a entrada de um atalho pelo texto portável `toTrigger()` ("midi:note:1:60:APC mini mk2"),
// guardado no mesmo campo das teclas: conflito, escopo e gravação valem igual para os dois.
struct MidiMessage
{
    enum class Kind { Note, ControlChange };

    Kind kind = Kind::Note;
    int channel = 1;
    int number = 0;
    QString device;

    bool operator==(const MidiMessage &) const = default;

    QString toTrigger() const;
    // nullopt se o texto não é de MIDI (são teclas) ou está malformado.
    static std::optional<MidiMessage> fromTrigger(const QString &trigger);
    static bool isTrigger(const QString &trigger);
    // Nome da nota com o dó central (60) em C3, como na maioria dos teclados e DAWs: "C3", "F#4".
    static QString noteName(int number);
};

} // namespace fourclip
