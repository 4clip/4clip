#include "FakeEngine.h"
#include "InputModel.h"
#include "MemorySecretStore.h"
#include "OutputController.h"
#include "RecordingController.h"
#include "StreamingController.h"
#include "OverlayController.h"
#include "SwitcherController.h"
#include "TriggerController.h"
#include "WebhookTriggers.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

constexpr InputId Pulpit = 1;
constexpr InputId Hymn = 2;
constexpr InputId Logo = 3;
constexpr InputId Lyrics = 4;

QList<Input> makeInputs()
{
    QList<Input> inputs;
    for (InputId id : {Pulpit, Hymn, Logo, Lyrics}) {
        Input input;
        input.id = id;
        input.name = QStringLiteral("Input %1").arg(id);
        inputs.append(input);
    }
    return inputs;
}

Trigger overlayIn(Trigger::When when, int channel, InputId input)
{
    return {when, Trigger::Action::OverlayIn, channel, input, {}, {}};
}

Trigger overlayOut(Trigger::When when, int channel)
{
    return {when, Trigger::Action::OverlayOut, channel, NoInput, {}, {}};
}

Trigger recording(Trigger::When when, Trigger::Action action)
{
    return {when, action, 0, NoInput, {}, {}};
}

Trigger sendWebhook(Trigger::When when, const QString &webhook)
{
    return {when, Trigger::Action::SendWebhook, 0, NoInput, {}, webhook};
}

// Webhooks deste computador, como o TriggerController os vê.
class FakeWebhooks final : public WebhookTriggers
{
public:
    struct Call
    {
        QString webhook;
        InputId input;
        Trigger::When when;
    };

    QStringList known{QStringLiteral("wh_painel")};
    QList<Call> calls;

    bool hasWebhook(const QString &id) const override { return known.contains(id); }
    bool sendTrigger(const QString &id, InputId input, Trigger::When when) override
    {
        calls.append({id, input, when});
        return true;
    }
};

} // namespace

class TestTriggerController : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    OutputController *output = nullptr;
    TriggerController *triggers = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recordingConfig = nullptr;
    QTemporaryDir recordingDir;

    void setTriggers(InputId id, const QList<Trigger> &list)
    {
        Input input = *inputs->find(id);
        input.triggers = list;
        QVERIFY(inputs->replace(input));
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeInputs());
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        switcher->reset(Pulpit, Hymn);
        overlays = new OverlayController(engine, inputs, this);
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recordingConfig = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        recordingConfig->update({{QStringLiteral("folder"), recordingDir.path()}});
        output = new OutputController(engine, streaming, recordingConfig, this);
        triggers = new TriggerController(inputs, switcher, overlays, output, this);
    }

    void cleanup()
    {
        delete triggers;
        delete output;
        delete streaming;
        delete recordingConfig;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
    }

    void runsOffAirOfOldProgramBeforeOnAirOfNew()
    {
        overlays->toggle(0, Lyrics);
        setTriggers(Pulpit, {overlayOut(Trigger::When::OffAir, 0)});
        setTriggers(Hymn, {overlayIn(Trigger::When::OnAir, 0, Logo)});
        engine->overlayCalls.clear();

        switcher->cutDirect(Hymn);

        QCOMPARE(overlays->channels()[0], Logo);
        const QList<QPair<int, InputId>> expected{{0, NoInput}, {0, Logo}};
        QCOMPARE(engine->overlayCalls, expected);
    }

    void transitionRunsTriggersWhenItFinishes()
    {
        setTriggers(Hymn, {overlayIn(Trigger::When::OnAir, 1, Logo)});

        switcher->runTransition(QStringLiteral("Fade"));
        QCOMPARE(overlays->channels()[1], NoInput);

        engine->finish();
        QCOMPARE(overlays->channels()[1], Logo);
    }

    void onlyTriggersOfTheMatchingMomentRun()
    {
        setTriggers(Pulpit, {overlayIn(Trigger::When::OnAir, 0, Logo)});
        setTriggers(Hymn, {overlayIn(Trigger::When::OffAir, 1, Logo)});

        switcher->cutDirect(Hymn);

        QVERIFY(engine->overlayCalls.isEmpty());
    }

    void nothingRunsWhenProgramDoesNotChange()
    {
        setTriggers(Pulpit, {overlayIn(Trigger::When::OnAir, 0, Logo), overlayOut(Trigger::When::OffAir, 1)});

        switcher->reset(Pulpit, Lyrics); // emite programIdChanged com o mesmo program

        QVERIFY(engine->overlayCalls.isEmpty());
    }

    void overlayInKeepsInputAlreadyOnChannel()
    {
        overlays->toggle(2, Logo);
        setTriggers(Hymn, {overlayIn(Trigger::When::OnAir, 2, Logo)});
        engine->overlayCalls.clear();

        switcher->cutDirect(Hymn);

        QCOMPARE(overlays->channels()[2], Logo);
        QVERIFY(engine->overlayCalls.isEmpty());
    }

    void overlayInReplacesOtherInputOnChannel()
    {
        overlays->toggle(3, Lyrics);
        setTriggers(Hymn, {overlayIn(Trigger::When::OnAir, 3, Logo)});

        switcher->cutDirect(Hymn);

        QCOMPARE(overlays->channels()[3], Logo);
    }

    void overlayOutClearsChannel()
    {
        overlays->toggle(1, Logo);
        setTriggers(Hymn, {overlayOut(Trigger::When::OnAir, 1)});

        switcher->cutDirect(Hymn);

        QCOMPARE(overlays->channels()[1], NoInput);
    }

    void invalidChannelOrUnknownInputIsIgnored()
    {
        overlays->toggle(0, Lyrics);
        setTriggers(Hymn, {
                              overlayIn(Trigger::When::OnAir, -1, Logo),
                              overlayIn(Trigger::When::OnAir, OverlayChannelCount, Logo),
                              overlayIn(Trigger::When::OnAir, 0, 999),
                              overlayIn(Trigger::When::OnAir, 0, NoInput),
                              overlayOut(Trigger::When::OnAir, OverlayChannelCount),
                          });
        engine->overlayCalls.clear();

        switcher->cutDirect(Hymn);

        QVERIFY(engine->overlayCalls.isEmpty());
        QCOMPARE(overlays->channels()[0], Lyrics);
    }

    void startRecordingOnlyWhenStopped()
    {
        setTriggers(Hymn, {recording(Trigger::When::OnAir, Trigger::Action::StartRecording)});
        setTriggers(Pulpit, {recording(Trigger::When::OnAir, Trigger::Action::StartRecording)});

        switcher->cutDirect(Hymn);
        QVERIFY(output->recording());

        QSignalSpy spy(engine, &Engine::recordingStateChanged);
        switcher->cutDirect(Pulpit);
        QVERIFY(output->recording());
        QCOMPARE(spy.count(), 0);
    }

    void stopRecordingOnlyWhenRecording()
    {
        setTriggers(Hymn, {recording(Trigger::When::OnAir, Trigger::Action::StopRecording)});
        QSignalSpy spy(engine, &Engine::recordingStateChanged);

        switcher->cutDirect(Hymn);
        QCOMPARE(spy.count(), 0);

        output->toggleRecording();
        switcher->cutDirect(Pulpit);
        switcher->cutDirect(Hymn);
        QVERIFY(!output->recording());
        QCOMPARE(spy.count(), 2);
    }

    void resetSkipsTriggersWhenProjectOpens()
    {
        setTriggers(Pulpit, {overlayOut(Trigger::When::OffAir, 0)});
        setTriggers(Hymn, {overlayIn(Trigger::When::OnAir, 0, Logo)});

        triggers->reset(Hymn);
        switcher->reset(Hymn, Pulpit);

        QVERIFY(engine->overlayCalls.isEmpty());

        switcher->cutDirect(Pulpit);
        switcher->cutDirect(Hymn);
        QCOMPARE(overlays->channels()[0], Logo);
    }

    void sendWebhookWithTheInputAndMoment()
    {
        FakeWebhooks webhooks;
        triggers->setWebhooks(&webhooks);
        setTriggers(Pulpit, {sendWebhook(Trigger::When::OffAir, QStringLiteral("wh_painel"))});
        setTriggers(Hymn, {sendWebhook(Trigger::When::OnAir, QStringLiteral("wh_painel"))});

        switcher->cutDirect(Hymn);

        QCOMPARE(webhooks.calls.size(), 2);
        QCOMPARE(webhooks.calls.at(0).input, Pulpit);
        QCOMPARE(webhooks.calls.at(0).when, Trigger::When::OffAir);
        QCOMPARE(webhooks.calls.at(1).input, Hymn);
        QCOMPARE(webhooks.calls.at(1).when, Trigger::When::OnAir);
        triggers->setWebhooks(nullptr);
    }

    // Preset aberto em outro computador (ou webhook apagado): o gatilho não faz nada.
    void webhookThatDoesNotExistHereIsIgnored()
    {
        FakeWebhooks webhooks;
        triggers->setWebhooks(&webhooks);
        setTriggers(Hymn, {sendWebhook(Trigger::When::OnAir, QStringLiteral("wh_de_outra_maquina"))});

        switcher->cutDirect(Hymn);

        QVERIFY(webhooks.calls.isEmpty());
        triggers->setWebhooks(nullptr);
        setTriggers(Pulpit, {sendWebhook(Trigger::When::OnAir, QStringLiteral("wh_painel"))});
        switcher->cutDirect(Pulpit); // sem webhooks ligados: também não quebra
    }

    void sendWebhookSurvivesTheList()
    {
        const QList<Trigger> list{sendWebhook(Trigger::When::OnAir, QStringLiteral("wh_painel"))};
        QCOMPARE(Trigger::fromList(Trigger::toList(list)), list);
        QVariantMap noTarget = Trigger::toList(list).first().toMap();
        noTarget.insert(QStringLiteral("webhook"), QString());
        QVERIFY(Trigger::fromList({noTarget}).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestTriggerController)
#include "tst_triggercontroller.moc"
