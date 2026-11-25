#include "AudioSettingsController.h"
#include "FakeEngine.h"
#include "HeadphonesSolo.h"
#include "InputModel.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// "Solo nos fones" (aba Áudio das propriedades): a saída dos fones toca só um input, um por vez,
// e o solo segue os fones e o input.
class TestHeadphonesSolo : public QObject
{
    Q_OBJECT

private:
    static constexpr InputId Camera = 1;
    static constexpr InputId Picture = 2;
    static constexpr InputId Clip = 3;

    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    AudioSettingsController *settings = nullptr;
    HeadphonesSolo *solo = nullptr;

    static Input input(InputId id, InputKind::Value kind)
    {
        Input result;
        result.id = id;
        result.kind = kind;
        result.name = QStringLiteral("Input %1").arg(id);
        return result;
    }

    static AudioSettings withHeadphones(const QString &device)
    {
        AudioSettings audio;
        audio.headphonesDevice = device;
        return audio;
    }

    static AudioOutputRoute phones(const QString &device = QStringLiteral("fones"))
    {
        return {AudioMixes::Master, device};
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs({input(Camera, InputKind::Camera), input(Picture, InputKind::Image),
                           input(Clip, InputKind::Video)});
        settings = new AudioSettingsController(engine, this);
        settings->reset(withHeadphones(QStringLiteral("fones")));
        solo = new HeadphonesSolo(engine, inputs, settings, this);
    }

    void cleanup()
    {
        delete solo;
        delete settings;
        delete inputs;
        delete engine;
    }

    void soloSendsHeadphonesRouteAndInput()
    {
        QVERIFY(solo->available());
        QVERIFY(solo->setSolo(Camera, true));
        QCOMPARE(solo->input(), Camera);
        QCOMPARE(engine->soloCalls.size(), 1);
        QCOMPARE(engine->soloCalls.last(), qMakePair(phones(), Camera));

        QVERIFY(solo->setSolo(Camera, false));
        QCOMPARE(solo->input(), NoInput);
        QCOMPARE(engine->soloCalls.last(), qMakePair(phones(), NoInput));
    }

    void onlyOneSoloAtATime()
    {
        solo->setSolo(Camera, true);
        solo->setSolo(Clip, true);
        QCOMPARE(solo->input(), Clip);
        QCOMPARE(engine->soloCalls.size(), 2);
        QCOMPARE(engine->soloCalls.last(), qMakePair(phones(), Clip));
    }

    void turningOffAnotherInputDoesNothing()
    {
        solo->setSolo(Camera, true);
        QVERIFY(solo->setSolo(Clip, false));
        QCOMPARE(solo->input(), Camera);
        QCOMPARE(engine->soloCalls.size(), 1);
    }

    void unknownInputIsRefused()
    {
        QVERIFY(!solo->setSolo(42, true));
        QVERIFY(!solo->setSolo(NoInput, true));
        QCOMPARE(solo->input(), NoInput);
        QVERIFY(engine->soloCalls.isEmpty());
    }

    void inputWithoutAudioIsRefused()
    {
        solo->setSolo(Camera, true);
        QVERIFY(!solo->setSolo(Picture, true));
        QCOMPARE(solo->input(), Camera); // o solo que havia continua
        QCOMPARE(engine->soloCalls.size(), 1);
    }

    void unavailableWithoutHeadphones()
    {
        settings->reset(AudioSettings());
        QVERIFY(!solo->available());
        QVERIFY(!solo->setSolo(Camera, true));
        QVERIFY(engine->soloCalls.isEmpty());
    }

    void removingHeadphonesTurnsSoloOff()
    {
        solo->setSolo(Camera, true);
        settings->reset(AudioSettings());
        QCOMPARE(solo->input(), NoInput);
        QVERIFY(!solo->available());
        QCOMPARE(engine->soloCalls.last(), qMakePair(phones(), NoInput)); // a rota antiga
    }

    void changingHeadphonesDeviceResendsSolo()
    {
        solo->setSolo(Camera, true);
        settings->reset(withHeadphones(QStringLiteral("outros fones")));
        QCOMPARE(solo->input(), Camera);
        QCOMPARE(engine->soloCalls.last(), qMakePair(phones(QStringLiteral("outros fones")), Camera));
    }

    void removingSoloInputTurnsSoloOff()
    {
        solo->setSolo(Camera, true);
        inputs->remove(Clip); // outro input: nada muda
        QCOMPARE(solo->input(), Camera);
        inputs->remove(Camera);
        QCOMPARE(solo->input(), NoInput);
        QCOMPARE(engine->soloCalls.last(), qMakePair(phones(), NoInput));
    }

    // Os ids se repetem entre presets: o input de mesmo id no preset novo é outro.
    void openingProjectTurnsSoloOff()
    {
        solo->setSolo(Camera, true);
        inputs->setInputs({input(Camera, InputKind::Camera)});
        QCOMPARE(solo->input(), NoInput);
        solo->setSolo(Camera, true);
        solo->reset();
        QCOMPARE(solo->input(), NoInput);
        QCOMPARE(engine->soloCalls.last(), qMakePair(phones(), NoInput));
    }

    void changedOnlyOnRealChange()
    {
        QSignalSpy spy(solo, &HeadphonesSolo::changed);
        solo->setSolo(Camera, true);
        solo->setSolo(Camera, true);
        solo->setSolo(Clip, false);
        solo->setSolo(Picture, true);
        QCOMPARE(spy.count(), 1);
        settings->reset(withHeadphones(QStringLiteral("outros fones"))); // segue, sem mudar nada visível
        QCOMPARE(spy.count(), 1);
        settings->reset(AudioSettings());
        QCOMPARE(spy.count(), 2);
    }
};

QTEST_GUILESS_MAIN(TestHeadphonesSolo)
#include "tst_headphonessolo.moc"
