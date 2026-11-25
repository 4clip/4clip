#include "FakeEngine.h"
#include "RecordingController.h"
#include "ReplayController.h"

#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Replay: segue a opção do preset (liga, desliga, religa com outra duração) e salva o trecho
// guardado na pasta das gravações.
class TestReplayController : public QObject
{
    Q_OBJECT

private:
    const QDateTime when{QDate(2026, 11, 16), QTime(18, 2, 35)};
    QTemporaryDir dir;
    FakeEngine *engine = nullptr;
    RecordingController *recording = nullptr;
    ReplayController *replay = nullptr;

    void enable(bool on) { recording->update({{QStringLiteral("replayEnabled"), on}}); }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, [this] { return when; },
                                            keepChosenMix, this);
        recording->update({{QStringLiteral("folder"), dir.path()}});
        replay = new ReplayController(engine, recording, this);
    }

    void cleanup()
    {
        delete replay;
        delete recording;
        delete engine;
    }

    void offByDefault()
    {
        QVERIFY(engine->replayStarts.isEmpty());
        QVERIFY(!replay->active());
    }

    void turningOnStartsTheBufferWithTheProgramQuality()
    {
        QSignalSpy active(replay, &ReplayController::activeChanged);
        enable(true);
        QCOMPARE(engine->replayStarts.size(), 1);
        QCOMPARE(engine->replayStarts.first().first, 30);
        QCOMPARE(engine->replayStarts.first().second.codec, RecordingTarget::Codec::H264);
        QCOMPARE(engine->replayStarts.first().second.videoKbps, 12000);
        QVERIFY(replay->active());
        QCOMPARE(active.size(), 1);
    }

    void openingAPresetWithReplayOnStartsIt()
    {
        RecordingSettings settings;
        settings.folder = dir.path();
        settings.multiCorder.replayEnabled = true;
        settings.multiCorder.replaySeconds = 60;
        recording->reset(settings);
        QCOMPARE(engine->replayStarts.size(), 1);
        QCOMPARE(engine->replayStarts.first().first, 60);
    }

    void turningOffStopsIt()
    {
        enable(true);
        enable(false);
        QCOMPARE(engine->replayStops, 1);
        engine->confirmReplayStopped();
        QVERIFY(!replay->active());
        QCOMPARE(engine->replayStarts.size(), 1); // não religa
    }

    void newDurationRestartsAfterTheStop()
    {
        enable(true);
        recording->update({{QStringLiteral("replaySeconds"), 90}});
        QCOMPARE(engine->replayStops, 1);
        QCOMPARE(engine->replayStarts.size(), 1); // espera a parada
        engine->confirmReplayStopped();
        QCOMPARE(engine->replayStarts.size(), 2);
        QCOMPARE(engine->replayStarts.last().first, 90);
        QVERIFY(replay->active());
    }

    // O replay usa a mixagem da gravação: trocá-la religa o buffer com o encoder novo.
    void changingRecordingMixRestartsReplay()
    {
        enable(true);
        QCOMPARE(engine->replayStarts.first().second.audioMix, AudioMixes::Master);
        recording->update({{QStringLiteral("audioMix"), 2}});
        QCOMPARE(engine->replayStops, 1);
        engine->confirmReplayStopped();
        QCOMPARE(engine->replayStarts.size(), 2);
        QCOMPARE(engine->replayStarts.last().second.audioMix, 2);
    }

    // Bus da gravação desligado: o replay volta ao Master (a mixagem efetiva mudou).
    void turningOffBusMovesReplayToMaster()
    {
        delete replay; // só o replay deste teste ouve o motor
        replay = nullptr;
        AudioSettings audio;
        audio.bus(2).active = true;
        RecordingController resolved([] { return QStringLiteral("Evento"); }, [this] { return when; },
                                     [&audio](int mix) { return audio.effectiveMix(mix); }, nullptr);
        resolved.update({{QStringLiteral("folder"), dir.path()}, {QStringLiteral("audioMix"), 2}});
        ReplayController onBus(engine, &resolved, nullptr);
        resolved.update({{QStringLiteral("replayEnabled"), true}});
        QCOMPARE(engine->replayStarts.last().second.audioMix, 2);

        audio.bus(2).active = false;
        resolved.mixesChanged();
        engine->confirmReplayStopped();
        QCOMPARE(engine->replayStarts.last().second.audioMix, AudioMixes::Master);
    }

    void otherSettingsDoNotRestart()
    {
        enable(true);
        recording->update({{QStringLiteral("namePattern"), QStringLiteral("{preset}")}});
        QCOMPARE(engine->replayStops, 0);
    }

    void engineThatRefusesIsNotRetriedInALoop()
    {
        engine->acceptOutputs = false;
        enable(true);
        emit engine->replayBufferStateChanged(false);
        QCOMPARE(engine->replayStarts.size(), 1);
        QVERIFY(!replay->active());
    }

    void savingWithoutTheBufferIsRefused()
    {
        QSignalSpy failed(replay, &ReplayController::failed);
        QVERIFY(!replay->save());
        QCOMPARE(failed.size(), 1);
        QVERIFY(engine->replaySaves.isEmpty());
    }

    void savingUsesAFreeNameInTheRecordingsFolder()
    {
        enable(true);
        QVERIFY(replay->save());
        QCOMPARE(engine->replaySaves.size(), 1);
        const QFileInfo file(engine->replaySaves.first());
        QCOMPARE(file.fileName(), QStringLiteral("Evento_2026-11-16_18-02-35_001.mp4"));
        QCOMPARE(file.absolutePath(), QFileInfo(dir.path()).absoluteFilePath());
    }

    void savedReplayBecomesAShortNotice()
    {
        enable(true);
        QSignalSpy saved(replay, &ReplayController::saved);
        QSignalSpy refreshed(recording, &RecordingController::changed);
        emit engine->replaySaved(dir.filePath(QStringLiteral("Evento_001.mp4")));
        QCOMPARE(saved.size(), 1);
        QCOMPARE(saved.first().first().toString(), QStringLiteral("Replay salvo: Evento_001.mp4"));
        QCOMPARE(refreshed.size(), 1); // "Gravações recentes" relê a pasta
    }

    void engineFailureIsReported()
    {
        QSignalSpy failed(replay, &ReplayController::failed);
        emit engine->replayFailed(QStringLiteral("disco cheio"));
        QCOMPARE(failed.size(), 1);
        QVERIFY(failed.first().first().toString().contains(QStringLiteral("disco cheio")));
    }

    // O nome livre do segundo arquivo só existe depois que o primeiro foi gravado: um segundo F9
    // antes do aviso do primeiro é recusado, e não manda o mesmo caminho de novo.
    void secondSaveWaitsForTheFirstFile()
    {
        enable(true);
        QSignalSpy failed(replay, &ReplayController::failed);
        QVERIFY(replay->save());
        QVERIFY(!replay->save());
        QCOMPARE(engine->replaySaves.size(), 1);
        QCOMPARE(failed.size(), 1);

        QFile first(engine->replaySaves.first());
        QVERIFY(first.open(QIODevice::WriteOnly));
        first.close();
        emit engine->replaySaved(first.fileName());
        QVERIFY(replay->save());
        QCOMPARE(engine->replaySaves.size(), 2);
        QVERIFY(engine->replaySaves.at(0) != engine->replaySaves.at(1));
        QFile::remove(first.fileName());
    }

    void failedSaveAllowsTheNextOne()
    {
        enable(true);
        QVERIFY(replay->save());
        emit engine->replayFailed(QStringLiteral("disco cheio"));
        QVERIFY(replay->save());
        QCOMPARE(engine->replaySaves.size(), 2);
    }

    // Recusado pelo motor: outra mudança da gravação (abrir a página, trocar a pasta) não tenta
    // de novo nem repete o erro; outra duração, ou desligar e ligar, tenta.
    void refusedRequestIsRetriedOnlyWhenItChanges()
    {
        engine->acceptOutputs = false;
        enable(true);
        emit engine->replayBufferStateChanged(false);
        recording->refresh();
        recording->update({{QStringLiteral("namePattern"), QStringLiteral("{preset}")}});
        QCOMPARE(engine->replayStarts.size(), 1);
        recording->update({{QStringLiteral("replaySeconds"), 60}});
        QCOMPARE(engine->replayStarts.size(), 2);
        emit engine->replayBufferStateChanged(false);
        enable(false);
        enable(true);
        QCOMPARE(engine->replayStarts.size(), 3);
    }

    void memoryNotifiesOnlyWhenItChanges()
    {
        QSignalSpy changed(replay, &ReplayController::changed);
        recording->refresh();
        recording->update({{QStringLiteral("namePattern"), QStringLiteral("{preset}")}});
        QCOMPARE(changed.size(), 0);
        recording->update({{QStringLiteral("replaySeconds"), 60}});
        QCOMPARE(changed.size(), 1);
    }

    void durationLimitsComeFromTheDomain()
    {
        QCOMPARE(replay->minSeconds(), MultiCorderSettings::ReplayMinSeconds);
        QCOMPARE(replay->maxSeconds(), MultiCorderSettings::ReplayMaxSeconds);
        QCOMPARE(replay->stepSeconds(), MultiCorderSettings::ReplayStepSeconds);
    }

    void memoryEstimateFollowsDurationAndQuality()
    {
        QSignalSpy changed(replay, &ReplayController::changed);
        QCOMPARE(replay->megabytes(), 46);
        recording->update({{QStringLiteral("replaySeconds"), 60}});
        QCOMPARE(replay->megabytes(), 91);
        QVERIFY(changed.size() >= 1);
    }
};

QTEST_MAIN(TestReplayController)
#include "tst_replaycontroller.moc"
