#include "DemoProject.h"
#include "ExternalOutputController.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MemorySecretStore.h"
#include "MultiCorderController.h"
#include "OutputController.h"
#include "RecordingController.h"
#include "ReplayController.h"
#include "ScreenList.h"
#include "StreamingController.h"
#include "TrainingMode.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

class OneScreen final : public ScreenList
{
public:
    QList<ScreenInfo> screens() const override
    {
        return {{QStringLiteral("Built-in"), QStringLiteral("Tela do MacBook"), 3024, 1964, 120, true}};
    }
};

} // namespace

// Modo treino (tour do primeiro evento): nenhuma saída liga enquanto ele dura (gravar,
// transmitir, MultiCorder, replay, telão, saídas externas), e tudo volta ao sair dele.
class TestTrainingMode : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    MemorySecretStore secrets;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    MultiCorderController *multiCorder = nullptr;
    ReplayController *replay = nullptr;
    OneScreen screens;
    ExternalOutputController *externalOutputs = nullptr;
    TrainingMode *training = nullptr;

    void addReadyYouTube()
    {
        const QString id = streaming->addDestination(QStringLiteral("youtube"));
        streaming->setKey(id, QStringLiteral("abcd-1234"));
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        recording->update({{QStringLiteral("folder"), dir.path()}});
        output = new OutputController(engine, streaming, recording, this);
        multiCorder = new MultiCorderController({engine, inputs, recording, output}, this);
        replay = new ReplayController(engine, recording, this);
        externalOutputs = new ExternalOutputController(engine, &screens, inputs, QStringLiteral("ESTUDIO"), this);
        training = new TrainingMode(this);
        output->setTrainingMode(training);
        multiCorder->setTrainingMode(training);
        replay->setTrainingMode(training);
        externalOutputs->setTrainingMode(training);
    }

    void cleanup()
    {
        delete externalOutputs;
        delete replay;
        delete multiCorder;
        delete output;
        delete recording;
        delete streaming;
        delete inputs;
        delete training;
        delete engine;
    }

    void activeChangesOnlyWhenItChanges()
    {
        QSignalSpy spy(training, &TrainingMode::activeChanged);
        training->setActive(true);
        training->setActive(true);
        training->setActive(false);
        QCOMPARE(spy.count(), 2);
    }

    void recordingAndStreamingRefuseInTraining()
    {
        addReadyYouTube();
        training->setActive(true);
        QSignalSpy refused(training, &TrainingMode::refused);
        QSignalSpy failed(output, &OutputController::failed);
        output->toggleRecording();
        output->toggleStreaming();
        QVERIFY(!engine->recording);
        QVERIFY(!engine->streaming);
        QCOMPARE(refused.count(), 2); // um aviso só, o do modo treino
        QCOMPARE(refused.first().first().toString(), TrainingMode::refusal());
        QCOMPARE(failed.count(), 0); // recusa esperada não é erro

        training->setActive(false);
        output->toggleRecording();
        QVERIFY(engine->recording);
    }

    void fullscreenRefusesInTraining()
    {
        training->setActive(true);
        QSignalSpy refused(training, &TrainingMode::refused);
        output->toggleFullscreenOutput();
        QVERIFY(!output->fullscreenOutput());
        externalOutputs->setScreenOutputActive(true);
        QVERIFY(!externalOutputs->screenOutputActive());
        QCOMPARE(refused.count(), 2);
    }

    void externalOutputsRefuseToTurnOnButCanTurnOff()
    {
        externalOutputs->setActive(1, true);
        QVERIFY(externalOutputs->settings()[1].active);
        training->setActive(true);
        QSignalSpy refused(training, &TrainingMode::refused);
        externalOutputs->setActive(2, true);
        QVERIFY(!externalOutputs->settings()[2].active);
        QCOMPARE(refused.count(), 1);
        externalOutputs->setActive(1, false); // desligar sempre vale
        QVERIFY(!externalOutputs->settings()[1].active);
    }

    void multiCorderRefusesInTraining()
    {
        multiCorder->setMarked(1, true);
        training->setActive(true);
        QSignalSpy refused(training, &TrainingMode::refused);
        QSignalSpy failed(multiCorder, &MultiCorderController::failed);
        multiCorder->start();
        QVERIFY(engine->isoStarts.isEmpty());
        QCOMPARE(refused.count(), 1);
        QCOMPARE(failed.count(), 0);
    }

    void replayStopsDuringTrainingAndComesBack()
    {
        recording->update({{QStringLiteral("replayEnabled"), true}});
        QCOMPARE(engine->replayStarts.size(), 1);
        QVERIFY(replay->active());

        training->setActive(true);
        QCOMPARE(engine->replayStops, 1);
        engine->confirmReplayStopped();
        QVERIFY(!replay->active());
        QSignalSpy refused(training, &TrainingMode::refused);
        QVERIFY(!replay->save());
        QCOMPARE(refused.count(), 1);

        training->setActive(false);
        QCOMPARE(engine->replayStarts.size(), 2);
    }

    // Trocar o modo (ou tirar) não deixa a ligação antiga: o modo velho não mexe mais no replay.
    void replayFollowsOnlyTheCurrentTrainingMode()
    {
        recording->update({{QStringLiteral("replayEnabled"), true}});
        TrainingMode other;
        replay->setTrainingMode(&other);
        training->setActive(true);
        QCOMPARE(engine->replayStops, 0);
        replay->setTrainingMode(nullptr);
        other.setActive(true);
        QCOMPARE(engine->replayStops, 0);
    }
};

QTEST_GUILESS_MAIN(TestTrainingMode)
#include "tst_trainingmode.moc"
