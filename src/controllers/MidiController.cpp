#include "MidiController.h"

#include "Logging.h"
#include "MidiInput.h"
#include "ShortcutController.h"

namespace fourclip {

namespace {

QVariantMap describeDevice(const QString &device, bool connected, int shortcutCount)
{
    return {
        {QStringLiteral("name"), device},
        {QStringLiteral("connected"), connected},
        {QStringLiteral("shortcutCount"), shortcutCount},
    };
}

} // namespace

MidiController::MidiController(MidiInput *input, ShortcutController *shortcuts, QObject *parent)
    : QObject(parent)
    , m_input(input)
    , m_shortcuts(shortcuts)
{
    Q_ASSERT(input && shortcuts);
    connect(input, &MidiInput::eventReceived, this, &MidiController::handleEvent);
    connect(input, &MidiInput::devicesChanged, this, &MidiController::refreshDevices);
    // Atalho novo ou apagado muda a contagem por aparelho (e pode trazer um aparelho desligado).
    connect(shortcuts, &ShortcutController::changed, this, &MidiController::refreshDevices);
    refreshDevices();
}

QStringList MidiController::connectedDevices() const
{
    return m_input ? m_input->devices() : QStringList{};
}

void MidiController::rescan()
{
    if (m_input)
        m_input->rescan();
    refreshDevices();
    if (m_scanned)
        return;
    m_scanned = true;
    emit scannedChanged();
}

void MidiController::handleEvent(const MidiEvent &event)
{
    const std::optional<MidiMessage> press = m_detector.press(event);
    if (!press)
        return;
    qCDebug(lcMidi) << "Pad" << press->toTrigger();
    m_shortcuts->handleMidi(*press);
}

void MidiController::refreshDevices()
{
    const QHash<QString, int> usage = shortcutsPerDevice();
    const QStringList connected = connectedDevices();
    QVariantList devices;
    for (const QString &device : connected)
        devices.append(describeDevice(device, true, usage.value(device)));
    // Desligados agora, mas com atalhos: em ordem alfabética (o QHash não tem ordem fixa).
    QStringList offline = usage.keys();
    offline.removeIf([&connected](const QString &device) { return connected.contains(device); });
    offline.sort(Qt::CaseInsensitive);
    for (const QString &device : offline)
        devices.append(describeDevice(device, false, usage.value(device)));
    if (devices == m_devices)
        return;
    m_devices = devices;
    emit devicesChanged();
}

QHash<QString, int> MidiController::shortcutsPerDevice() const
{
    QHash<QString, int> usage;
    for (const Shortcut &shortcut : m_shortcuts->all()) {
        if (const std::optional<MidiMessage> message = MidiMessage::fromTrigger(shortcut.keys))
            ++usage[message->device];
    }
    return usage;
}

} // namespace fourclip
