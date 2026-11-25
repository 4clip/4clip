#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MediaController.h"
#include "MemorySecretStore.h"
#include "MidiController.h"
#include "MidiInput.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "RecordingController.h"
#include "ShortcutController.h"
#include "ShortcutRunner.h"
#include "StreamingController.h"
#include "SwitcherController.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

const QString Pad = QStringLiteral("APC mini mk2");
constexpr std::uint8_t NoteOnChannel1 = 0x90;

} // namespace

// Porta MIDI falsa: o teste conecta aparelhos e toca pads.
class FakeMidiInput final : public MidiInput
{
    Q_OBJECT

public:
    using MidiInput::MidiInput;

    QStringList devices() const override { return m_devices; }
    void rescan() override { ++rescans; }

    void setDevices(const QStringList &devices)
    {
        m_devices = devices;
        emit devicesChanged();
    }
    void tap(int note, const QString &device = Pad) { emit eventReceived({device, NoteOnChannel1, std::uint8_t(note), 100}); }

    int rescans = 0;

private:
    QStringList m_devices;
};

// Pads MIDI nos atalhos: tocar executa, gravar guarda o pad, conflito e preset como nas teclas,
// e a lista de aparelhos (conectados e desligados com atalhos).
class TestMidiController : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    MediaController *media = nullptr;
    ShortcutRunner *runner = nullptr;
    QSettings *settings = nullptr;
    ShortcutController *shortcuts = nullptr;
    FakeMidiInput *port = nullptr;
    MidiController *midi = nullptr;
    int settingsCount = 0;

    InputId inputAt(int row) const { return inputs->inputs().at(row).id; }

    static QString padTrigger(int note, const QString &device = Pad)
    {
        return MidiMessage{MidiMessage::Kind::Note, 1, note, device}.toTrigger();
    }

    QString addPadShortcut(int note, int gridPosition, bool presetScoped = false)
    {
        return shortcuts->add({{QStringLiteral("keys"), padTrigger(note)},
                               {QStringLiteral("action"), QStringLiteral("previewInput")},
                               {QStringLiteral("number"), gridPosition},
                               {QStringLiteral("presetScoped"), presetScoped}});
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        output = new OutputController(engine, streaming, recording, this);
        media = new MediaController(engine, inputs, this);
        runner = new ShortcutRunner({inputs, switcher, overlays, output, media, nullptr, nullptr, nullptr}, this);
        settings = new QSettings(dir.filePath(QStringLiteral("m%1.ini").arg(++settingsCount)), QSettings::IniFormat, this);
        shortcuts = new ShortcutController(settings, inputs, runner, this);
        port = new FakeMidiInput(this);
        midi = new MidiController(port, shortcuts, this);
    }

    void cleanup()
    {
        delete midi;
        delete port;
        delete shortcuts;
        delete runner;
        delete media;
        delete output;
        delete recording;
        delete streaming;
        delete overlays;
        delete switcher;
        delete inputs;
        delete settings;
        delete engine;
    }

    void tappingAPadRunsItsShortcut()
    {
        QVERIFY(!addPadShortcut(36, 3).isEmpty());
        port->tap(36);
        QCOMPARE(switcher->previewId(), inputAt(2));
    }

    void samePadOnAnotherDeviceDoesNothing()
    {
        addPadShortcut(36, 3);
        const InputId before = switcher->previewId();
        port->tap(36, QStringLiteral("Launchpad"));
        QCOMPARE(switcher->previewId(), before);
    }

    void recordingKeepsThePadWithoutRunningAnything()
    {
        addPadShortcut(36, 3);
        const InputId before = switcher->previewId();
        shortcuts->startRecording();
        port->tap(36);
        QVERIFY(!shortcuts->recording());
        QCOMPARE(shortcuts->recordedKeys(), padTrigger(36));
        QCOMPARE(switcher->previewId(), before);
    }

    void suspendedIgnoresPadsButStillRecords()
    {
        addPadShortcut(36, 3);
        const InputId before = switcher->previewId();
        shortcuts->setSuspended(true);
        port->tap(36);
        QCOMPARE(switcher->previewId(), before);
        shortcuts->startRecording();
        port->tap(40);
        QCOMPARE(shortcuts->recordedKeys(), padTrigger(40));
    }

    void presetPadWinsOverGlobal()
    {
        addPadShortcut(36, 3);
        addPadShortcut(36, 5, true);
        port->tap(36);
        QCOMPARE(switcher->previewId(), inputAt(4));
    }

    void samePadTwiceIsAConflict()
    {
        const QString id = addPadShortcut(36, 3);
        QVERIFY(shortcuts->conflictFor(padTrigger(36), id).isEmpty());
        addPadShortcut(36, 5);
        QVERIFY(!shortcuts->conflictFor(padTrigger(36), id).isEmpty());
        QVERIFY(shortcuts->conflictFor(padTrigger(37), {}).isEmpty());
    }

    void padShortcutsShowTheDeviceAndNote()
    {
        addPadShortcut(60, 3);
        const QVariantMap row = shortcuts->shortcuts().constLast().toMap();
        QCOMPARE(row.value(QStringLiteral("midiDevice")).toString(), Pad);
        QCOMPARE(row.value(QStringLiteral("keysText")).toString(), QStringLiteral("APC mini mk2 · nota C3 (canal 1)"));
        QCOMPARE(row.value(QStringLiteral("padText")).toString(), QStringLiteral("nota C3 (canal 1)"));
        QVERIFY(shortcuts->shortcuts().constFirst().toMap().value(QStringLiteral("midiDevice")).toString().isEmpty());
    }

    void buttonHintsIgnorePads()
    {
        shortcuts->remove(QStringLiteral("cut"));
        shortcuts->add({{QStringLiteral("keys"), padTrigger(36)}, {QStringLiteral("action"), QStringLiteral("cut")}});
        QVERIFY(shortcuts->keysFor(QStringLiteral("cut")).isEmpty());
    }

    void padShortcutsSurviveRestart()
    {
        addPadShortcut(36, 3);
        delete midi;
        delete shortcuts;
        shortcuts = new ShortcutController(settings, inputs, runner, this);
        midi = new MidiController(port, shortcuts, this);
        port->tap(36);
        QCOMPARE(switcher->previewId(), inputAt(2));
    }

    void connectedDevicesAreListed()
    {
        QSignalSpy changed(midi, &MidiController::devicesChanged);
        port->setDevices({Pad});
        QCOMPARE(changed.count(), 1);
        QCOMPARE(midi->connectedDevices(), QStringList{Pad});
        const QVariantMap device = midi->devices().constFirst().toMap();
        QCOMPARE(device.value(QStringLiteral("name")).toString(), Pad);
        QVERIFY(device.value(QStringLiteral("connected")).toBool());
        QCOMPARE(device.value(QStringLiteral("shortcutCount")).toInt(), 0);
        port->setDevices({Pad});
        QCOMPARE(changed.count(), 1); // nada mudou: sem aviso
    }

    void disconnectedDeviceWithShortcutsStaysListed()
    {
        port->setDevices({Pad});
        addPadShortcut(36, 3);
        addPadShortcut(37, 4);
        port->setDevices({});
        QCOMPARE(midi->devices().size(), 1);
        const QVariantMap device = midi->devices().constFirst().toMap();
        QVERIFY(!device.value(QStringLiteral("connected")).toBool());
        QCOMPARE(device.value(QStringLiteral("shortcutCount")).toInt(), 2);
        // Voltou: o mesmo pad funciona de novo.
        port->setDevices({Pad});
        port->tap(37);
        QCOMPARE(switcher->previewId(), inputAt(3));
    }

    void rescanAsksThePortAndMarksScanned()
    {
        QSignalSpy scanned(midi, &MidiController::scannedChanged);
        midi->rescan();
        midi->rescan();
        QCOMPARE(port->rescans, 2);
        QVERIFY(midi->scanned());
        QCOMPARE(scanned.count(), 1);
    }
};

QTEST_MAIN(TestMidiController)
#include "tst_midicontroller.moc"
