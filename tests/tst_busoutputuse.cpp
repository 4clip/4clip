#include "BusOutputUse.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MemorySecretStore.h"
#include "MultiCorderController.h"
#include "OutputController.h"
#include "RecordingController.h"
#include "ReplayController.h"
#include "StreamingController.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Quem usa cada bus fora do mixer (coluna USO de Configurações › Áudio) e a trava que não deixa
// desligar um bus que leva o som de uma saída no ar.
class TestBusOutputUse : public QObject
{
    Q_OBJECT

private:
    static constexpr int BusA = 1;
    static constexpr int BusB = 2;
    static constexpr int BusC = 3;

    QTemporaryDir dir;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    MultiCorderController *multiCorder = nullptr;
    ReplayController *replay = nullptr;
    BusOutputUse *use = nullptr;

    QString addReadyDestination(int mix)
    {
        const QString id = streaming->addDestination(QStringLiteral("youtube"));
        streaming->setKey(id, QStringLiteral("chave"));
        streaming->updateDestination(id, {{QStringLiteral("audioMix"), mix}});
        return id;
    }

    QVariantMap busUse(int mix) const { return use->busUse().at(mix - AudioMixes::FirstBus).toMap(); }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        recording->update({{QStringLiteral("folder"), dir.path()}});
        output = new OutputController(engine, streaming, recording, this);
        multiCorder = new MultiCorderController({engine, inputs, recording, output}, this);
        replay = new ReplayController(engine, recording, this);
        use = new BusOutputUse({streaming, recording, output, multiCorder, replay}, this);
    }

    void cleanup()
    {
        delete use;
        delete replay;
        delete multiCorder;
        delete output;
        delete recording;
        delete streaming;
        delete inputs;
        delete engine;
        secrets = MemorySecretStore();
    }

    void usageShowsStreamingAndRecording()
    {
        QCOMPARE(use->busUse().size(), AudioMixes::BusCount);
        QSignalSpy changed(use, &BusOutputUse::changed);
        addReadyDestination(BusA);
        recording->update({{QStringLiteral("audioMix"), BusB}});

        QCOMPARE(busUse(BusA).value(QStringLiteral("letter")).toString(), QStringLiteral("A"));
        QVERIFY(busUse(BusA).value(QStringLiteral("streaming")).toBool());
        QVERIFY(!busUse(BusA).value(QStringLiteral("recording")).toBool());
        QVERIFY(busUse(BusB).value(QStringLiteral("recording")).toBool());
        QVERIFY(!busUse(BusB).value(QStringLiteral("streaming")).toBool());
        QVERIFY(!busUse(BusC).value(QStringLiteral("streaming")).toBool());
        QVERIFY(changed.count() >= 2);

        const int before = int(changed.count());
        recording->update({{QStringLiteral("namePattern"), QStringLiteral("{preset}")}});
        QCOMPARE(changed.count(), before); // nada mudou no uso dos buses
    }

    void disabledDestinationDoesNotCount()
    {
        const QString id = addReadyDestination(BusA);
        streaming->updateDestination(id, {{QStringLiteral("enabled"), false}});
        QVERIFY(!busUse(BusA).value(QStringLiteral("streaming")).toBool());
    }

    void refusesOnlyWhileOnAir()
    {
        addReadyDestination(BusA);
        QVERIFY(use->deactivationRefusal(BusA).isEmpty()); // nada no ar

        output->toggleStreaming();
        QVERIFY(output->streaming());
        const QString refusal = use->deactivationRefusal(BusA);
        QVERIFY(!refusal.isEmpty());
        QVERIFY(refusal.contains(QStringLiteral("A")));
        QVERIFY(use->deactivationRefusal(BusB).isEmpty()); // ninguém no ar usa o B
        QVERIFY(use->deactivationRefusal(AudioMixes::Master).isEmpty());

        output->toggleStreaming();
        QVERIFY(!output->streaming());
        QVERIFY(use->deactivationRefusal(BusA).isEmpty());
    }

    void recordingOnBusLocksIt()
    {
        recording->update({{QStringLiteral("audioMix"), BusB}});
        output->toggleRecording();
        QVERIFY(output->recording());
        QVERIFY(!use->deactivationRefusal(BusB).isEmpty());
        QVERIFY(use->deactivationRefusal(BusA).isEmpty());
        output->toggleRecording();
        QVERIFY(use->deactivationRefusal(BusB).isEmpty());
    }

    // O replay usa a mixagem da gravação: com ele ligado, o bus também fica travado.
    void replayOnBusLocksIt()
    {
        recording->update({{QStringLiteral("audioMix"), BusC}, {QStringLiteral("replayEnabled"), true}});
        QVERIFY(replay->active());
        QVERIFY(!output->recording());
        QVERIFY(!use->deactivationRefusal(BusC).isEmpty());
    }

    // O encoder no ar continua lendo o bus da partida: trocar a escolha do destino no ar não
    // destrava o bus (senão desligá-lo calaria a transmissão), e o bus escolhido no ar não trava.
    void changingTheChoiceOnAirKeepsTheBusThatWentOnAir()
    {
        const QString id = addReadyDestination(BusA);
        output->toggleStreaming();
        QVERIFY(output->streaming());
        streaming->updateDestination(id, {{QStringLiteral("audioMix"), BusB}});

        QVERIFY(!use->deactivationRefusal(BusA).isEmpty());
        QVERIFY(use->deactivationRefusal(BusB).isEmpty());
    }

    void changingTheRecordingChoiceOnAirKeepsTheBusThatWentOnAir()
    {
        recording->update({{QStringLiteral("audioMix"), BusB}});
        output->toggleRecording();
        QVERIFY(output->recording());
        recording->update({{QStringLiteral("audioMix"), AudioMixes::Master}});

        QVERIFY(!use->deactivationRefusal(BusB).isEmpty());
        output->toggleRecording();
        QVERIFY(use->deactivationRefusal(BusB).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestBusOutputUse)
#include "tst_busoutputuse.moc"
