#include "AudioModel.h"
#include "AudioRouting.h"
#include "AudioSettingsController.h"
#include "FakeEngine.h"
#include "ProjectSerializer.h"
#include "SampleRateController.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace take;
using take::test::FakeEngine;

// Buses A–E: domínio (letras, volume do vMix, rotas de saída, preset antigo), roteamento dos
// canais chegando ao motor só com buses ativos, saídas físicas e fones (some e volta) e a taxa
// de amostragem guardada por computador.
class TestAudioBuses : public QObject
{
    Q_OBJECT

private:
    static constexpr int MasterRow = 0;
    static constexpr int MicRow = 1;
    static constexpr int DeskRow = 2;
    static constexpr int BusA = 1;
    static constexpr int BusB = 2;

    FakeEngine *engine = nullptr;
    AudioModel *channels = nullptr;
    AudioSettingsController *settings = nullptr;
    AudioRouting *routing = nullptr;

    static QList<AudioChannel> mixerChannels()
    {
        AudioChannel master;
        master.name = QStringLiteral("Master");
        master.master = true;
        AudioChannel mic;
        mic.name = QStringLiteral("Microfone");
        mic.device = QStringLiteral("default");
        AudioChannel desk;
        desk.name = QStringLiteral("Mesa");
        desk.device = QStringLiteral("default");
        desk.mixes = AudioMixes::MasterOnly | AudioMixes::bit(BusA); // marcado, bus ainda desligado
        return {master, mic, desk};
    }

    // O último roteamento que o motor recebeu para `channel` (-1: nenhum).
    int sentTo(int channel) const
    {
        for (qsizetype i = engine->mixesCalls.size() - 1; i >= 0; --i) {
            if (engine->mixesCalls.at(i).first == channel)
                return engine->mixesCalls.at(i).second;
        }
        return -1;
    }

    void activate(const QString &letter, const QVariantMap &more = {})
    {
        QVariantMap fields = more;
        fields.insert(QStringLiteral("active"), true);
        settings->updateBus(letter, fields);
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        engine->outputDevices.append({QStringLiteral("usb-3-4"), QStringLiteral("Interface USB 3–4")});
        channels = new AudioModel(this);
        settings = new AudioSettingsController(engine, this);
        routing = new AudioRouting(engine, channels, settings, this);
        channels->setChannels(mixerChannels());
        routing->reset();
    }

    void cleanup()
    {
        delete routing;
        delete settings;
        delete channels;
        delete engine;
    }

    // --- Domínio ---

    void lettersRoundTrip()
    {
        QCOMPARE(AudioMixes::letter(AudioMixes::Master), QStringLiteral("M"));
        QCOMPARE(AudioMixes::letter(5), QStringLiteral("E"));
        QCOMPARE(AudioMixes::fromLetter(QStringLiteral(" c ")), 3);
        QCOMPARE(AudioMixes::fromLetter(QStringLiteral("master")), AudioMixes::Master);
        QCOMPARE(AudioMixes::fromLetter(QStringLiteral("F")), -1); // a libobs só tem A–E
        QCOMPARE(AudioMixes::letters(AudioMixes::fromLetters({QStringLiteral("B"), QStringLiteral("M")})),
                 (QStringList{QStringLiteral("M"), QStringLiteral("B")}));
    }

    void volumeLikeVmix()
    {
        QCOMPARE(AudioVolume::dbFromPercent(100), 0.0);
        QVERIFY(qAbs(AudioVolume::dbFromPercent(50) + 6.02) < 0.01);
        QCOMPARE(AudioVolume::dbFromPercent(0), AudioVolume::MinDb);
        QCOMPARE(AudioVolume::percentFromDb(0.0), 100);
        QCOMPARE(AudioVolume::percentFromDb(6.0), 100); // acima de 0 dB a escala do vMix para em 100
        QCOMPARE(AudioVolume::percentFromDb(-60.0), 0);
        QCOMPARE(AudioVolume::percentFromDb(AudioVolume::dbFromPercent(37)), 37);
    }

    void outputRoutesOnlyForActiveBuses()
    {
        AudioSettings audio;
        audio.bus(BusA).outputDevice = QStringLiteral("usb-1-2");
        QVERIFY(audio.outputRoutes().isEmpty()); // bus A desligado: não toca

        audio.bus(BusA).active = true;
        audio.headphonesDevice = QStringLiteral("fones");
        audio.headphonesMix = BusB; // bus B desligado: fones calados
        QCOMPARE(audio.outputRoutes(), (QList<AudioOutputRoute>{{BusA, QStringLiteral("usb-1-2")}}));

        audio.headphonesMix = AudioMixes::Master;
        QCOMPARE(audio.outputRoutes().last(), (AudioOutputRoute{AudioMixes::Master, QStringLiteral("fones")}));
        QCOMPARE(audio.availableMixes(), AudioMixes::Mask(AudioMixes::MasterOnly | AudioMixes::bit(BusA)));
    }

    void headphonesSameAsBusDoesNotPlayTwice()
    {
        AudioSettings audio;
        audio.bus(BusA) = {QString(), true, QStringLiteral("usb-1-2")};
        audio.headphonesDevice = QStringLiteral("usb-1-2");
        audio.headphonesMix = BusA;
        QCOMPARE(audio.outputRoutes().size(), 1);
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

    void busesAndHeadphonesRoundTripInPreset()
    {
        Project project;
        project.audio.bus(3) = {QStringLiteral("Retorno do palco"), true, QStringLiteral("usb-3-4")};
        project.audio.headphonesDevice = QStringLiteral("usb-1-2");
        project.audio.headphonesMix = 3;
        project.audioChannels = mixerChannels();
        Project back;
        QString error;
        QVERIFY2(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &back, &error), qPrintable(error));
        QCOMPARE(back.audio, project.audio);
        QCOMPARE(back.audioChannels.at(DeskRow).mixes, project.audioChannels.at(DeskRow).mixes);
        QCOMPARE(back.audioChannels.at(MicRow).mixes, AudioMixes::MasterOnly);
    }

    // Preset de antes dos buses: canal no Master; A/B marcados continuam marcados.
    void oldPresetKeepsMasterAndMarkedBuses()
    {
        const QJsonObject old{
            {QStringLiteral("take"), 1},
            {QStringLiteral("name"), QStringLiteral("Antigo")},
            {QStringLiteral("audio"),
             QJsonArray{QJsonObject{{QStringLiteral("name"), QStringLiteral("Mic")}, {QStringLiteral("busA"), false}},
                        QJsonObject{{QStringLiteral("name"), QStringLiteral("Mesa")},
                                    {QStringLiteral("busA"), true},
                                    {QStringLiteral("busB"), true}}}},
            {QStringLiteral("audioSettings"), QJsonObject{{QStringLiteral("mono"), true}}},
        };
        Project project;
        QString error;
        QVERIFY2(ProjectSerializer::fromJson(QJsonDocument(old).toJson(), &project, &error), qPrintable(error));
        QCOMPARE(project.audioChannels.at(0).mixes, AudioMixes::MasterOnly);
        QCOMPARE(AudioMixes::letters(project.audioChannels.at(1).mixes),
                 (QStringList{QStringLiteral("M"), QStringLiteral("A"), QStringLiteral("B")}));
        for (const AudioBus &bus : project.audio.buses)
            QVERIFY(!bus.active); // sem buses no arquivo: todos desligados, nada muda no som
        QCOMPARE(project.audio.headphonesMix, AudioMixes::Master);
    }

    // --- Roteamento chegando ao motor ---

    void onlyMasterReachesEngineWhileBusesAreOff()
    {
        QCOMPARE(sentTo(MicRow), int(AudioMixes::MasterOnly));
        QCOMPARE(sentTo(DeskRow), int(AudioMixes::MasterOnly)); // A marcado, mas desligado
        QCOMPARE(sentTo(MasterRow), -1);                         // o Master não tem fonte
    }

    void activatingBusRoutesMarkedChannels()
    {
        activate(QStringLiteral("A"));
        QCOMPARE(sentTo(DeskRow), int(AudioMixes::MasterOnly | AudioMixes::bit(BusA)));
        QCOMPARE(sentTo(MicRow), int(AudioMixes::MasterOnly));

        settings->updateBus(QStringLiteral("A"), {{QStringLiteral("active"), false}});
        QCOMPARE(sentTo(DeskRow), int(AudioMixes::MasterOnly));
        QVERIFY(channels->mixes(DeskRow) & AudioMixes::bit(BusA)); // a marca fica no canal
    }

    void togglingSendsOnlyWhatChanged()
    {
        activate(QStringLiteral("B"));
        const qsizetype before = engine->mixesCalls.size();
        routing->toggle(MicRow, QStringLiteral("B"));
        QCOMPARE(engine->mixesCalls.size(), before + 1);
        QCOMPARE(engine->mixesCalls.last(), (QPair<int, int>{MicRow, int(AudioMixes::MasterOnly | AudioMixes::bit(BusB))}));

        settings->update({{QStringLiteral("referenceDb"), -20}}); // nada de roteamento mudou
        QCOMPARE(engine->mixesCalls.size(), before + 1);
    }

    void inactiveBusAndMasterRowAreRefused()
    {
        QVERIFY(!routing->setRouted(MicRow, BusB, true).isEmpty());
        QVERIFY(!routing->setRouted(MasterRow, BusA, true).isEmpty());
        QVERIFY(!routing->setRouted(MicRow, 9, true).isEmpty());
        QVERIFY(!routing->setRouted(42, BusA, true).isEmpty());
        QCOMPARE(channels->mixes(MicRow), AudioMixes::MasterOnly);
        // Tirar do Master vale (o canal só nos buses, como no vMix).
        QVERIFY(routing->setRouted(MicRow, AudioMixes::Master, false).isEmpty());
        QCOMPARE(sentTo(MicRow), 0);
    }

    void masterOnlyForAllClearsBuses()
    {
        activate(QStringLiteral("A"));
        routing->setRouted(MicRow, AudioMixes::Master, false);
        routing->masterOnlyForAll();
        QCOMPARE(channels->mixes(MicRow), AudioMixes::MasterOnly);
        QCOMPARE(channels->mixes(DeskRow), AudioMixes::MasterOnly);
        QCOMPARE(sentTo(DeskRow), int(AudioMixes::MasterOnly));
    }

    void usageCountsChannelsAndHeadphones()
    {
        QSignalSpy usage(routing, &AudioRouting::usageChanged);
        activate(QStringLiteral("A"));
        routing->toggle(MicRow, QStringLiteral("A"));
        settings->update({{QStringLiteral("headphonesDevice"), QStringLiteral("usb-1-2")},
                          {QStringLiteral("headphonesMix"), BusA}});
        const QVariantMap busA = routing->busUsage().at(0).toMap();
        QCOMPARE(busA.value(QStringLiteral("channels")).toInt(), 2);
        QVERIFY(busA.value(QStringLiteral("headphones")).toBool());
        QCOMPARE(routing->busUsage().at(1).toMap().value(QStringLiteral("channels")).toInt(), 0);
        const qsizetype emitted = usage.count();
        settings->update({{QStringLiteral("mono"), true}}); // uso igual: sem sinal
        QCOMPARE(usage.count(), emitted);
    }

    // --- Saídas físicas e fones (porta falsa no motor) ---

    void busOutputGoesToEngine()
    {
        activate(QStringLiteral("C"), {{QStringLiteral("outputDevice"), QStringLiteral("usb-3-4")}});
        QCOMPARE(engine->outputsCalls.last(), (QList<AudioOutputRoute>{{3, QStringLiteral("usb-3-4")}}));

        settings->updateBus(QStringLiteral("C"), {{QStringLiteral("outputDevice"), QStringLiteral("usb-1-2")}});
        QCOMPARE(engine->outputsCalls.last(), (QList<AudioOutputRoute>{{3, QStringLiteral("usb-1-2")}}));

        settings->updateBus(QStringLiteral("C"), {{QStringLiteral("active"), false}});
        QVERIFY(engine->outputsCalls.last().isEmpty());
    }

    void unknownOutputDeviceIsIgnored()
    {
        activate(QStringLiteral("A"), {{QStringLiteral("outputDevice"), QStringLiteral("nao-existe")}});
        QVERIFY(settings->settings().bus(BusA).outputDevice.isEmpty());
        settings->update({{QStringLiteral("headphonesDevice"), QStringLiteral("nao-existe")}});
        QVERIFY(settings->settings().headphonesDevice.isEmpty());
    }

    void busNameAndLetterValidation()
    {
        settings->updateBus(QStringLiteral("D"), {{QStringLiteral("name"), QStringLiteral("  Fones do diretor ")}});
        QCOMPARE(settings->settings().bus(4).name, QStringLiteral("Fones do diretor"));
        const AudioSettings before = settings->settings();
        settings->updateBus(QStringLiteral("G"), {{QStringLiteral("active"), true}});
        settings->updateBus(QStringLiteral("M"), {{QStringLiteral("active"), true}});
        QCOMPARE(settings->settings(), before);
        QCOMPARE(settings->activeBuses().size(), 0);
    }

    void headphonesListenToChosenMix()
    {
        settings->update({{QStringLiteral("headphonesDevice"), QStringLiteral("usb-3-4")}});
        QCOMPARE(engine->outputsCalls.last(), (QList<AudioOutputRoute>{{AudioMixes::Master, QStringLiteral("usb-3-4")}}));

        settings->update({{QStringLiteral("headphonesMix"), BusB}}); // bus B desligado: fica no Master
        QCOMPARE(settings->settings().headphonesMix, AudioMixes::Master);
        activate(QStringLiteral("B"));
        settings->update({{QStringLiteral("headphonesMix"), BusB}});
        QCOMPARE(engine->outputsCalls.last(), (QList<AudioOutputRoute>{{BusB, QStringLiteral("usb-3-4")}}));
        settings->update({{QStringLiteral("headphonesMix"), 99}}); // inválida: volta ao Master
        QCOMPARE(settings->settings().headphonesMix, AudioMixes::Master);
    }

    // Desligar o bus que os fones ouvem (tela ou BusCAudioOff) não deixa os fones calados com a
    // tela mostrando "Master": eles passam a ouvir o Master de fato.
    void turningOffHeadphonesBusFallsBackToMaster()
    {
        activate(QStringLiteral("C"));
        settings->update({{QStringLiteral("headphonesDevice"), QStringLiteral("usb-3-4")}, {QStringLiteral("headphonesMix"), 3}});
        QCOMPARE(engine->outputsCalls.last(), (QList<AudioOutputRoute>{{3, QStringLiteral("usb-3-4")}}));

        settings->setBusActive(3, false);
        QCOMPARE(settings->settings().headphonesMix, AudioMixes::Master);
        QCOMPARE(engine->outputsCalls.last(), (QList<AudioOutputRoute>{{AudioMixes::Master, QStringLiteral("usb-3-4")}}));
        activate(QStringLiteral("C")); // religar não muda o que os fones ouvem sem ninguém escolher
        QCOMPARE(settings->settings().headphonesMix, AudioMixes::Master);

        AudioSettings saved; // preset com fones num bus desligado
        saved.headphonesMix = 4;
        QCOMPARE(AudioSettings::fromMap(saved.toMap()).headphonesMix, AudioMixes::Master);
    }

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

    // Monitoramento e fones no mesmo dispositivo tocariam os canais duas vezes (eco).
    void monitorSharingHeadphonesTurnsMonitoringOff()
    {
        AudioSettings shared;
        shared.monitorDevice = QStringLiteral("usb-3-4");
        QCOMPARE(shared.monitoringDevice(), QStringLiteral("usb-3-4"));
        shared.headphonesDevice = QStringLiteral("usb-3-4");
        QVERIFY(shared.monitorSharesHeadphones());
        QVERIFY(shared.monitoringDevice().isEmpty());
        QCOMPARE(shared.usedDevices(), QStringList{QStringLiteral("usb-3-4")});

        QSignalSpy changed(settings, &AudioSettingsController::changed);
        settings->update({{QStringLiteral("monitorDevice"), QStringLiteral("usb-3-4")},
                          {QStringLiteral("headphonesDevice"), QStringLiteral("usb-3-4")}});
        QVERIFY(settings->monitorSharesHeadphones());
        QVERIFY(engine->audioSettingsCalls.last().monitoringDevice().isEmpty());
        QCOMPARE(changed.count(), 1);
    }

    // buses/activeBuses só avisam quando os buses mudam: o atraso de sincronia, arrastado,
    // não recria os botões de envio de cada faixa a cada passo.
    void busesNotifyOnlyWhenBusesChange()
    {
        QSignalSpy buses(settings, &AudioSettingsController::busesChanged);
        QSignalSpy changed(settings, &AudioSettingsController::changed);
        settings->update({{QStringLiteral("syncOffsetMs"), 40}});
        settings->update({{QStringLiteral("syncOffsetMs"), 80}});
        QCOMPARE(changed.count(), 2);
        QCOMPARE(buses.count(), 0);
        activate(QStringLiteral("A"));
        QCOMPARE(buses.count(), 1);
        settings->updateBus(QStringLiteral("A"), {{QStringLiteral("name"), QStringLiteral("Palco")}});
        QCOMPARE(buses.count(), 2);
    }

    // O fone USB da técnica sai: o bus A, que toca em outra interface, não é recriado.
    void deviceChangeReappliesOnlyThatDevice()
    {
        activate(QStringLiteral("A"), {{QStringLiteral("outputDevice"), QStringLiteral("usb-1-2")}});
        settings->update({{QStringLiteral("headphonesDevice"), QStringLiteral("usb-3-4")}});
        engine->reapplyCalls.clear();

        engine->outputDevices.removeIf([](const DeviceInfo &d) { return d.id == QStringLiteral("usb-3-4"); });
        settings->refreshDevices();
        QCOMPARE(engine->reapplyCalls, (QList<QStringList>{{QStringLiteral("usb-3-4")}}));
    }

    // A placa parou com erro (USB que soltou e voltou entre duas conferências, troca de taxa no
    // sistema) com o dispositivo ainda na lista: recria só essa saída, sem aviso se voltar.
    void silentOutputWithDevicePresentIsReopened()
    {
        activate(QStringLiteral("A"), {{QStringLiteral("outputDevice"), QStringLiteral("usb-3-4")}});
        QSignalSpy errors(settings, &AudioSettingsController::errorOccurred);
        engine->reapplyCalls.clear();

        engine->silentOutputs = {{BusA, QStringLiteral("usb-3-4")}};
        settings->refreshDevices();
        QCOMPARE(engine->reapplyCalls, (QList<QStringList>{{QStringLiteral("usb-3-4")}}));
        QVERIFY(engine->silentOutputs.isEmpty());
        QCOMPARE(errors.count(), 0);
    }

    // Recriar não adiantou (formato recusado, placa travada): avisa uma vez e não insiste a cada
    // conferência (cortaria o monitoramento no mesmo dispositivo); escolher de novo tenta outra vez.
    void silentOutputThatStaysSilentWarnsOnce()
    {
        engine->refusingDevices = {QStringLiteral("usb-3-4")};
        engine->silentOutputs = {{AudioMixes::Master, QStringLiteral("usb-3-4")}};
        QSignalSpy errors(settings, &AudioSettingsController::errorOccurred);
        settings->update({{QStringLiteral("headphonesDevice"), QStringLiteral("usb-3-4")}});
        QCOMPARE(errors.count(), 1); // não abriu já ao escolher
        QVERIFY(errors.first().first().toString().contains(QStringLiteral("fones")));
        QCOMPARE(engine->reapplyCalls.size(), 1);

        settings->refreshDevices();
        settings->refreshDevices();
        QCOMPARE(errors.count(), 1);
        QCOMPARE(engine->reapplyCalls.size(), 1);

        settings->update({{QStringLiteral("headphonesDevice"), QStringLiteral("usb-3-4")}}); // de novo
        QCOMPARE(engine->reapplyCalls.size(), 2);
        QCOMPARE(errors.count(), 2);

        engine->refusingDevices.clear();
        settings->update({{QStringLiteral("headphonesDevice"), QStringLiteral("usb-3-4")}});
        QVERIFY(engine->silentOutputs.isEmpty());
        QCOMPARE(errors.count(), 2);
    }

    void busOutputUnpluggedWarnsAndComesBack()
    {
        activate(QStringLiteral("C"), {{QStringLiteral("outputDevice"), QStringLiteral("usb-3-4")}});
        QSignalSpy errors(settings, &AudioSettingsController::errorOccurred);
        const QList<DeviceInfo> plugged = engine->outputDevices;

        engine->outputDevices.removeLast();
        settings->refreshDevices();
        QCOMPARE(errors.count(), 1);
        QVERIFY(errors.first().first().toString().contains(QStringLiteral("bus C")));
        QCOMPARE(engine->reapplyMonitoringCalls, 1);
        settings->refreshDevices(); // continua fora: não repete
        QCOMPARE(errors.count(), 1);

        engine->outputDevices = plugged;
        settings->refreshDevices();
        QCOMPARE(engine->reapplyMonitoringCalls, 2);
        QCOMPARE(errors.count(), 1);
    }

    void headphonesMissingOnOpenWarns()
    {
        QSignalSpy errors(settings, &AudioSettingsController::errorOccurred);
        AudioSettings saved;
        saved.headphonesDevice = QStringLiteral("fones-de-outro-computador");
        settings->reset(saved);
        QCOMPARE(errors.count(), 1);
        QVERIFY(errors.first().first().toString().contains(QStringLiteral("fones")));
        // Continua guardado e aparece marcado na lista.
        QVERIFY(settings->outputDevices().last().toMap().value(QStringLiteral("missing")).toBool());
        QCOMPARE(engine->outputsCalls.last().size(), 1);
    }

    void inactiveBusWithMissingDeviceNeverWarns()
    {
        QSignalSpy errors(settings, &AudioSettingsController::errorOccurred);
        AudioSettings saved;
        saved.bus(BusA).outputDevice = QStringLiteral("de-outro-computador");
        settings->reset(saved);
        QCOMPARE(errors.count(), 0);
    }

    void choosingSameBusOutputAgainReapplies()
    {
        activate(QStringLiteral("A"), {{QStringLiteral("outputDevice"), QStringLiteral("usb-3-4")}});
        settings->updateBus(QStringLiteral("A"), {{QStringLiteral("outputDevice"), QStringLiteral("usb-3-4")}});
        QCOMPARE(engine->reapplyMonitoringCalls, 1);
    }

    // --- Taxa de amostragem ---

    void sampleRateIsSavedPerComputer()
    {
        QTemporaryDir dir;
        QSettings ini(dir.filePath(QStringLiteral("take.ini")), QSettings::IniFormat);
        QCOMPARE(SampleRateController::saved(ini), DefaultAudioSampleRate);

        SampleRateController rate(&ini, DefaultAudioSampleRate);
        QSignalSpy changed(&rate, &SampleRateController::chosenChanged);
        QVERIFY(!rate.restartNeeded());
        rate.choose(44100);
        QCOMPARE(rate.chosen(), 44100);
        QVERIFY(rate.restartNeeded()); // o motor continua a 48 kHz até reabrir
        rate.choose(32000);            // o Take não oferece
        rate.choose(44100);            // a mesma
        QCOMPARE(changed.count(), 1);
        QCOMPARE(SampleRateController::saved(ini), 44100);

        ini.setValue(QStringLiteral("audio/sampleRate"), 12345);
        QCOMPARE(SampleRateController::saved(ini), DefaultAudioSampleRate);
    }

    void sampleRateRunningComesFromEngine()
    {
        engine->sampleRate = 44100;
        SampleRateController rate(nullptr, engine->audioSampleRate());
        QCOMPARE(rate.running(), 44100);
        QVERIFY(!rate.restartNeeded());
    }
};

QTEST_GUILESS_MAIN(TestAudioBuses)
#include "tst_audiobuses.moc"
