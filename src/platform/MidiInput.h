#pragma once

#include "MidiMessage.h"

#include <QObject>
#include <QStringList>

#include <memory>

namespace fourclip {

// Porta de entrada MIDI: lista os aparelhos conectados e entrega os bytes que eles mandam.
// macOS: MacMidiInput (CoreMIDI); outras plataformas, testes e capturas (FOURCLIP_NO_DEVICES):
// NullMidiInput ou um falso. Os sinais saem sempre na thread do objeto (a principal).
class MidiInput : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    // Nomes dos aparelhos conectados agora, sem repetição (um aparelho pode ter várias portas).
    virtual QStringList devices() const = 0;
    // Procura de novo e reconecta tudo (o sistema já avisa sozinho quando um aparelho volta;
    // isto é o "Procurar dispositivos" da tela).
    virtual void rescan() = 0;

signals:
    void devicesChanged();
    void eventReceived(const fourclip::MidiEvent &event);
};

// Não encontra nada: plataformas sem implementação, testes e capturas.
class NullMidiInput final : public MidiInput
{
    Q_OBJECT

public:
    using MidiInput::MidiInput;

    QStringList devices() const override { return {}; }
    void rescan() override {}
};

// A do sistema: CoreMIDI no macOS; a nula nas outras plataformas ou com FOURCLIP_NO_DEVICES.
std::unique_ptr<MidiInput> makeSystemMidiInput();

} // namespace fourclip
