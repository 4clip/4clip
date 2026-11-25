#include "MacMidiInput.h"

#include "Logging.h"

#include <CoreMIDI/CoreMIDI.h>

#include <array>

namespace fourclip {

namespace {

constexpr std::uint32_t ChannelVoiceType = 0x2; // UMP: mensagem de canal MIDI 1.0 (uma palavra)
constexpr int TypeShift = 28;
constexpr int StatusShift = 16;
constexpr int Data1Shift = 8;
constexpr std::uint32_t ByteMask = 0xFF;
constexpr std::uint32_t StatusTypeMask = 0xF0;
constexpr std::uint32_t NoteOnStatus = 0x90;
constexpr std::uint32_t ControlChangeStatus = 0xB0;

// Tamanho de cada pacote UMP em palavras de 32 bits, pelo tipo (4 bits mais altos).
constexpr std::array<std::uint32_t, 16> WordsPerType{1, 1, 1, 2, 2, 4, 1, 1, 2, 2, 2, 3, 3, 4, 4, 4};

QString stringProperty(MIDIObjectRef object, CFStringRef property)
{
    CFStringRef value = nullptr;
    if (MIDIObjectGetStringProperty(object, property, &value) != noErr || !value)
        return {};
    const QString text = QString::fromCFString(value);
    CFRelease(value);
    return text;
}

// Nome do aparelho ("APC mini mk2"); fontes virtuais (de outro programa) não têm aparelho e
// ficam com o próprio nome.
QString deviceName(MIDIEndpointRef source)
{
    MIDIEntityRef entity = 0;
    MIDIDeviceRef device = 0;
    if (MIDIEndpointGetEntity(source, &entity) == noErr && entity
        && MIDIEntityGetDevice(entity, &device) == noErr && device) {
        const QString name = stringProperty(device, kMIDIPropertyName);
        if (!name.isEmpty())
            return name;
    }
    return stringProperty(source, kMIDIPropertyDisplayName);
}

bool isPressCandidate(std::uint32_t word)
{
    if ((word >> TypeShift) != ChannelVoiceType)
        return false;
    const std::uint32_t type = (word >> StatusShift) & StatusTypeMask;
    return type == NoteOnStatus || type == ControlChangeStatus;
}

template<typename Handler>
void forEachPressCandidate(const MIDIEventList *list, Handler handle)
{
    const MIDIEventPacket *packet = &list->packet[0];
    for (UInt32 p = 0; p < list->numPackets; ++p) {
        for (UInt32 w = 0; w < packet->wordCount; w += WordsPerType.at(packet->words[w] >> TypeShift)) {
            if (isPressCandidate(packet->words[w]))
                handle(packet->words[w]);
        }
        packet = MIDIEventPacketNext(packet);
    }
}

} // namespace

MacMidiInput::MacMidiInput(QObject *parent)
    : MidiInput(parent)
{
    createClient();
    connectSources();
}

MacMidiInput::~MacMidiInput()
{
    // Descartar o cliente descarta a porta e para os retornos do CoreMIDI.
    if (m_client)
        MIDIClientDispose(m_client);
}

void MacMidiInput::createClient()
{
    // Avisos de configuração (aparelho entrou ou saiu): refaz as ligações na thread do objeto.
    const OSStatus status = MIDIClientCreateWithBlock(CFSTR("4clip"), &m_client, ^(const MIDINotification *notification) {
        if (notification->messageID == kMIDIMsgSetupChanged)
            QMetaObject::invokeMethod(this, [this] { rescan(); }, Qt::QueuedConnection);
    });
    if (status != noErr) {
        qCWarning(lcMidi) << "CoreMIDI: não deu para criar o cliente" << status;
        m_client = 0;
        return;
    }
    createPort();
}

// Porta MIDI 1.0: cada mensagem chega como uma palavra UMP; só nota ligada e CC seguem adiante.
void MacMidiInput::createPort()
{
    const OSStatus status = MIDIInputPortCreateWithProtocol(
        m_client, CFSTR("4clip entrada"), kMIDIProtocol_1_0, &m_port,
        ^(const MIDIEventList *list, void *sourceRef) {
            const auto source = std::uint32_t(reinterpret_cast<std::uintptr_t>(sourceRef));
            forEachPressCandidate(list, [this, source](std::uint32_t word) {
                QMetaObject::invokeMethod(this, [this, source, word] { deliver(source, word); }, Qt::QueuedConnection);
            });
        });
    if (status != noErr) {
        qCWarning(lcMidi) << "CoreMIDI: não deu para criar a porta de entrada" << status;
        m_port = 0;
    }
}

void MacMidiInput::rescan()
{
    disconnectSources();
    connectSources();
}

void MacMidiInput::connectSources()
{
    if (!m_port)
        return;
    QStringList devices;
    const ItemCount count = MIDIGetNumberOfSources();
    for (ItemCount i = 0; i < count; ++i) {
        const MIDIEndpointRef source = MIDIGetSource(i);
        const QString name = deviceName(source);
        if (!source || name.isEmpty())
            continue;
        if (MIDIPortConnectSource(m_port, source, reinterpret_cast<void *>(std::uintptr_t(source))) != noErr)
            continue;
        m_sourceDevices.insert(source, name);
        if (!devices.contains(name))
            devices.append(name);
    }
    if (devices == m_devices)
        return;
    qCDebug(lcMidi) << "Aparelhos MIDI:" << devices;
    m_devices = devices;
    emit devicesChanged();
}

void MacMidiInput::disconnectSources()
{
    for (auto it = m_sourceDevices.cbegin(); it != m_sourceDevices.cend(); ++it)
        MIDIPortDisconnectSource(m_port, it.key());
    m_sourceDevices.clear();
}

void MacMidiInput::deliver(std::uint32_t source, std::uint32_t word)
{
    const QString device = m_sourceDevices.value(source);
    if (device.isEmpty())
        return; // fonte desligada entre o toque e a entrega
    emit eventReceived({device, std::uint8_t((word >> StatusShift) & ByteMask),
                        std::uint8_t((word >> Data1Shift) & ByteMask), std::uint8_t(word & ByteMask)});
}

} // namespace fourclip
