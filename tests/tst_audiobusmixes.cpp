#include "AudioSettingsController.h"
#include "FakeEngine.h"

#include <QSignalSpy>
#include <QTest>

using namespace take;
using take::test::FakeEngine;

// Buses usados pelas saídas: a rota do "Solo nos fones", a mixagem que vale para transmissão e
// gravação (bus desligado vira Master) e a trava de bus no ar.
class TestAudioBusMixes : public QObject
{
    Q_OBJECT

private:
    static constexpr int BusA = 1;
    static constexpr int BusB = 2;

    FakeEngine *engine = nullptr;
    AudioSettingsController *settings = nullptr;

    void activate(const QString &letter)
    {
        settings->updateBus(letter, {{QStringLiteral("active"), true}});
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        settings = new AudioSettingsController(engine, this);
    }

    void cleanup()
    {
        delete settings;
        delete engine;
    }

    // --- Rota do "Solo nos fones" ---

    void soloRouteIsHeadphonesRoute()
    {
        AudioSettings audio;
        audio.headphonesDevice = QStringLiteral("fones");
        QCOMPARE(audio.soloRoute(), (AudioOutputRoute{AudioMixes::Master, QStringLiteral("fones")}));
        QVERIFY(audio.outputRoutes().contains(*audio.soloRoute()));
    }

    void noSoloRouteWithoutHeadphones()
    {
        AudioSettings audio;
        QVERIFY(!audio.soloRoute());
        audio.headphonesDevice = QStringLiteral("fones");
        audio.headphonesMix = BusB; // bus desligado: os fones não tocam
        QVERIFY(!audio.soloRoute());
    }

    void soloRouteFollowsFallbackToMaster()
    {
        AudioSettings audio;
        audio.headphonesDevice = QStringLiteral("fones");
        audio.headphonesMix = BusB;
        QCOMPARE(audio.clamped().soloRoute(), (AudioOutputRoute{AudioMixes::Master, QStringLiteral("fones")}));
    }

    // Fones na mesma saída e mixagem de um bus: é a mesma saída física, e o solo toca nela.
    void soloRouteWhenHeadphonesShareBusOutput()
    {
        AudioSettings audio;
        audio.bus(BusA) = {QString(), true, QStringLiteral("usb-1-2")};
        audio.headphonesDevice = QStringLiteral("usb-1-2");
        audio.headphonesMix = BusA;
        QCOMPARE(audio.soloRoute(), (AudioOutputRoute{BusA, QStringLiteral("usb-1-2")}));
        QCOMPARE(audio.outputRoutes(), (QList<AudioOutputRoute>{*audio.soloRoute()}));
    }

    // --- Mixagem das saídas ---

    // A mixagem que vale para uma saída: o bus escolhido se está ativo; senão o Master.
    void effectiveMixFallsBackToMasterWhenBusIsOff()
    {
        AudioSettings audio;
        audio.bus(BusB).active = true;
        QCOMPARE(audio.effectiveMix(BusB), BusB);
        QCOMPARE(audio.effectiveMix(BusA), AudioMixes::Master); // desligado
        QCOMPARE(audio.effectiveMix(AudioMixes::Master), AudioMixes::Master);
        QCOMPARE(audio.effectiveMix(9), AudioMixes::Master);
        QCOMPARE(audio.effectiveMix(-1), AudioMixes::Master);
    }

    // Um bus que leva o som de uma saída no ar não é desligado: nem pela tela, nem pela API,
    // nem por "Restaurar padrões". O motor não recebe nada e o operador vê o motivo uma vez.
    void busOnAirCannotBeTurnedOff()
    {
        const QString reason = QStringLiteral("no ar");
        AudioSettingsController locked(engine, [&reason](int mix) { return mix == BusA ? reason : QString(); },
                                       nullptr);
        locked.updateBus(QStringLiteral("A"), {{QStringLiteral("active"), true}});
        locked.updateBus(QStringLiteral("B"), {{QStringLiteral("active"), true}});
        QVERIFY(locked.settings().bus(BusA).active);
        const qsizetype outputs = engine->outputsCalls.size();
        const qsizetype sent = engine->audioSettingsCalls.size();
        QSignalSpy errors(&locked, &AudioSettingsController::errorOccurred);

        locked.updateBus(QStringLiteral("A"), {{QStringLiteral("active"), false}});
        QCOMPARE(errors.count(), 1);
        QCOMPARE(errors.first().first().toString(), reason);
        QCOMPARE(locked.setBusActive(BusA, false), reason);
        locked.restoreDefaults();
        QCOMPARE(errors.count(), 3);
        QVERIFY(locked.settings().bus(BusA).active);
        QVERIFY(locked.settings().bus(BusB).active); // restoreDefaults recusado inteiro
        QCOMPARE(engine->outputsCalls.size(), outputs);
        QCOMPARE(engine->audioSettingsCalls.size(), sent);

        QVERIFY(locked.setBusActive(BusB, false).isEmpty()); // o B não está no ar
        QVERIFY(!locked.settings().bus(BusB).active);
        QCOMPARE(errors.count(), 3);
    }

    // Sem trava (ninguém no ar), desligar continua como antes.
    void busWithoutLockTurnsOff()
    {
        activate(QStringLiteral("A"));
        QSignalSpy errors(settings, &AudioSettingsController::errorOccurred);
        QVERIFY(settings->setBusActive(BusA, false).isEmpty());
        QVERIFY(!settings->settings().bus(BusA).active);
        QCOMPARE(errors.count(), 0);
    }
};

QTEST_GUILESS_MAIN(TestAudioBusMixes)
#include "tst_audiobusmixes.moc"
