#include "MidiMessage.h"
#include "MidiPressDetector.h"

#include <QTest>

using namespace fourclip;

namespace {

const QString Pad = QStringLiteral("APC mini mk2");

MidiEvent bytes(std::uint8_t status, std::uint8_t data1, std::uint8_t data2)
{
    return {Pad, status, data1, data2};
}

} // namespace

// Mensagem MIDI como entrada de atalho (texto portável) e o que conta como "apertou o pad".
class TestMidiMessage : public QObject
{
    Q_OBJECT

private slots:
    void triggerRoundTrips()
    {
        MidiMessage message{MidiMessage::Kind::ControlChange, 10, 21, QStringLiteral("nanoKONTROL2: porta 1")};
        const QString trigger = message.toTrigger();
        QVERIFY(MidiMessage::isTrigger(trigger));
        QCOMPARE(MidiMessage::fromTrigger(trigger), message);
    }

    void keysAndMalformedTriggersAreNotMidi()
    {
        QVERIFY(!MidiMessage::isTrigger(QStringLiteral("Ctrl+1")));
        QVERIFY(!MidiMessage::fromTrigger(QStringLiteral("Ctrl+1")));
        QVERIFY(!MidiMessage::fromTrigger(QStringLiteral("midi:note:1:60")));       // sem aparelho
        QVERIFY(!MidiMessage::fromTrigger(QStringLiteral("midi:note:17:60:Pad")));  // canal 1–16
        QVERIFY(!MidiMessage::fromTrigger(QStringLiteral("midi:note:1:128:Pad")));  // 0–127
        QVERIFY(!MidiMessage::fromTrigger(QStringLiteral("midi:pitch:1:60:Pad")));
    }

    void noteNamesPutMiddleCInOctaveThree()
    {
        QCOMPARE(MidiMessage::noteName(60), QStringLiteral("C3"));
        QCOMPARE(MidiMessage::noteName(61), QStringLiteral("C#3"));
        QCOMPARE(MidiMessage::noteName(0), QStringLiteral("C-2"));
        QCOMPARE(MidiMessage::noteName(127), QStringLiteral("G8"));
        QVERIFY(MidiMessage::noteName(128).isEmpty());
    }

    void noteOnIsAPressWithChannelAndNumber()
    {
        MidiPressDetector detector;
        const auto press = detector.press(bytes(0x92, 60, 100));
        QVERIFY(press);
        QCOMPARE(press->kind, MidiMessage::Kind::Note);
        QCOMPARE(press->channel, 3);
        QCOMPARE(press->number, 60);
        QCOMPARE(press->device, Pad);
    }

    void releasingTheNoteIsNotAPress()
    {
        MidiPressDetector detector;
        QVERIFY(!detector.press(bytes(0x80, 60, 64)));
        QVERIFY(!detector.press(bytes(0x90, 60, 0))); // nota ligada com velocidade 0 = soltou
    }

    void controlChangeFiresOncePerCrossing()
    {
        MidiPressDetector detector;
        QVERIFY(detector.press(bytes(0xB0, 21, 127)));
        QVERIFY(!detector.press(bytes(0xB0, 21, 100))); // fader subindo: não repete
        QVERIFY(!detector.press(bytes(0xB0, 21, 0)));   // soltou o botão
        QVERIFY(detector.press(bytes(0xB0, 21, 127)));  // apertou de novo
        QVERIFY(!detector.press(bytes(0xB0, 21, 40)));  // abaixo da metade
    }

    void eachControlKeepsItsOwnState()
    {
        MidiPressDetector detector;
        QVERIFY(detector.press(bytes(0xB0, 21, 127)));
        QVERIFY(detector.press(bytes(0xB0, 22, 127)));
        QVERIFY(detector.press(bytes(0xB1, 21, 127))); // outro canal
    }

    void otherMessagesAreIgnored()
    {
        MidiPressDetector detector;
        QVERIFY(!detector.press(bytes(0xE0, 0, 64)));  // pitch bend
        QVERIFY(!detector.press(bytes(0xA0, 60, 90))); // aftertouch
        QVERIFY(!detector.press(bytes(0xC0, 5, 0)));   // program change
    }
};

QTEST_MAIN(TestMidiMessage)
#include "tst_midimessage.moc"
