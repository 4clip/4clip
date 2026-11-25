#pragma once

#include "MidiInput.h"

#include <QHash>

#include <cstdint>

namespace fourclip {

// CoreMIDI: um cliente e uma porta de entrada ligada a todas as fontes do sistema. Quando a
// configuração muda (aparelho conectado ou desligado), refaz as ligações e avisa: um pad que
// volta funciona de novo sem o operador fazer nada. Os bytes chegam numa thread do CoreMIDI e
// são repassados para a thread do objeto.
class MacMidiInput final : public MidiInput
{
    Q_OBJECT

public:
    explicit MacMidiInput(QObject *parent = nullptr);
    ~MacMidiInput() override;
    MacMidiInput(const MacMidiInput &) = delete;
    MacMidiInput &operator=(const MacMidiInput &) = delete;

    QStringList devices() const override { return m_devices; }
    void rescan() override;

private:
    void createClient();
    void createPort();
    void connectSources();
    void disconnectSources();
    void deliver(std::uint32_t source, std::uint32_t word);

    std::uint32_t m_client = 0; // MIDIClientRef
    std::uint32_t m_port = 0;   // MIDIPortRef
    QHash<std::uint32_t, QString> m_sourceDevices; // MIDIEndpointRef da fonte → aparelho
    QStringList m_devices;
};

} // namespace fourclip
