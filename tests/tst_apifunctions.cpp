#include "ApiFunctions.h"
#include "ApiInputs.h"
#include "ApiProtocol.h"
#include "ApiState.h"
#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MediaController.h"
#include "MemorySecretStore.h"
#include "MultiCorderController.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "RecordingController.h"
#include "ReplayController.h"
#include "StreamingController.h"
#include "SwitcherController.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Funções da API (estilo vMix), referência a inputs, state() e eventos, sem rede.
// Projeto de demonstração: program = input 1, preview = input 4.
class TestApiFunctions : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    TransitionsController *transitions = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    MediaController *media = nullptr;
    MultiCorderController *multiCorder = nullptr;
    ReplayController *replay = nullptr;
    ApiFunctions *functions = nullptr;
    ApiState *state = nullptr;

    ApiTargets targets() const { return {inputs, switcher, overlays, output, media, multiCorder, replay}; }

    ApiResult run(const QString &name, const ApiParams &params = {}) { return functions->execute(name, params, allApiPermissions()); }
    ApiResult runWithInput(const QString &name, const QString &input) { return run(name, {{QStringLiteral("input"), input}}); }

    // Eventos emitidos, por nome.
    static QStringList eventNames(const QSignalSpy &spy)
    {
        QStringList names;
        for (const QList<QVariant> &call : spy)
            names.append(call.at(0).toString());
        return names;
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        const Project demo = makeDemoProject();
        inputs->setInputs(demo.inputs);
        transitions = new TransitionsController(this);
        switcher = new SwitcherController(engine, inputs, transitions, this);
        switcher->reset(demo.program, demo.preview);
        overlays = new OverlayController(engine, inputs, this);
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        recording->update({{QStringLiteral("folder"), dir.path()}});
        output = new OutputController(engine, streaming, recording, this);
        media = new MediaController(engine, inputs, this);
        multiCorder = new MultiCorderController({engine, inputs, recording, output}, this);
        replay = new ReplayController(engine, recording, this);
        functions = new ApiFunctions(targets());
        state = new ApiState(targets(), this);
    }

    void cleanup()
    {
        delete state;
        delete functions;
        delete replay;
        delete multiCorder;
        delete media;
        delete output;
        delete recording;
        delete streaming;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
    }

    void inputReferenceByNumberNameAndId_data()
    {
        QTest::addColumn<QString>("reference");
        QTest::addColumn<int>("expected");
        QTest::newRow("número 1") << QStringLiteral("1") << 1;
        QTest::newRow("número 3") << QStringLiteral("3") << 3;
        QTest::newRow("número com espaço") << QStringLiteral(" 2 ") << 2;
        QTest::newRow("nome exato") << QStringLiteral("Câmera Geral") << 2;
        QTest::newRow("id") << QStringLiteral("id:9") << 9;
        QTest::newRow("ID maiúsculo") << QStringLiteral("ID:5") << 5;
        QTest::newRow("número fora") << QStringLiteral("99") << int(NoInput);
        QTest::newRow("zero") << QStringLiteral("0") << int(NoInput);
        QTest::newRow("nome com outra caixa") << QStringLiteral("câmera geral") << int(NoInput);
        QTest::newRow("id inexistente") << QStringLiteral("id:99") << int(NoInput);
        QTest::newRow("id sem número") << QStringLiteral("id:x") << int(NoInput);
        QTest::newRow("vazio") << QString() << int(NoInput);
    }

    void inputReferenceByNumberNameAndId()
    {
        QFETCH(QString, reference);
        QFETCH(int, expected);
        QCOMPARE(ApiInputs::resolve(*inputs, reference), expected);
    }

    void namesIgnoreCase()
    {
        QVERIFY(run(QStringLiteral("cUT")).ok);
        QCOMPARE(switcher->programId(), 4);
        QVERIFY(functions->names().contains(QStringLiteral("overlayinput3out")));
    }

    void unknownFunctionFails()
    {
        const ApiResult result = run(QStringLiteral("Explode"));
        QVERIFY(!result.ok);
        QVERIFY(result.error.contains(QStringLiteral("Explode")));
        QCOMPARE(result.toJson().value(QStringLiteral("ok")).toBool(), false);
    }

    void cutSwapsPreviewIntoProgram()
    {
        QVERIFY(run(QStringLiteral("Cut")).ok);
        QCOMPARE(switcher->programId(), 4);
        QCOMPARE(switcher->previewId(), 1);
    }

    void cutWithInputTakesThatInput()
    {
        QVERIFY(runWithInput(QStringLiteral("Cut"), QStringLiteral("2")).ok);
        QCOMPARE(switcher->programId(), 2);
    }

    void fadeAndQuickPlayUseTheDefaultTransition()
    {
        for (const QString &name : {QStringLiteral("Fade"), QStringLiteral("QuickPlay")}) {
            QVERIFY(runWithInput(name, QStringLiteral("Câmera Coral")).ok);
            QCOMPARE(engine->startedTransitions.constLast().kind, TransitionKind::Fade);
            engine->finish();
            QCOMPARE(switcher->programId(), 3);
            QVERIFY(runWithInput(QStringLiteral("CutDirect"), QStringLiteral("1")).ok);
        }
    }

    // Como no vMix, Fade é sempre fade: o botão 1 configurado como Wipe não muda isso.
    void fadeAlwaysFadesWithTheGivenDuration()
    {
        transitions->setKind(0, QStringLiteral("Wipe"));
        QVERIFY(run(QStringLiteral("Fade"), {{QStringLiteral("duration"), QStringLiteral("1200")}}).ok);
        QCOMPARE(engine->startedTransitions.constLast().kind, TransitionKind::Fade);
        QCOMPARE(engine->startedTransitions.constLast().durationMs, 1200);
        engine->finish();
        QVERIFY(!run(QStringLiteral("Fade"), {{QStringLiteral("duration"), QStringLiteral("rápido")}}).ok);
    }

    void transitionByNameIgnoresCase()
    {
        QVERIFY(run(QStringLiteral("Transition"), {{QStringLiteral("transition"), QStringLiteral("wipe")}}).ok);
        QCOMPARE(engine->startedTransitions.constLast().kind, TransitionKind::Wipe);
        engine->finish();
        QCOMPARE(switcher->programId(), 4);
    }

    void unknownTransitionFails()
    {
        const ApiResult result = run(QStringLiteral("Transition"), {{QStringLiteral("transition"), QStringLiteral("Explosão")}});
        QVERIFY(!result.ok);
        QVERIFY(engine->startedTransitions.isEmpty());
    }

    void transitionsWaitForTheRunningOne()
    {
        QVERIFY(run(QStringLiteral("QuickPlay")).ok);
        QVERIFY(!run(QStringLiteral("Cut")).ok);
        QVERIFY(!runWithInput(QStringLiteral("PreviewInput"), QStringLiteral("2")).ok);
        QVERIFY(!runWithInput(QStringLiteral("CutDirect"), QStringLiteral("2")).ok);
        QCOMPARE(engine->startedTransitions.size(), 1);
        engine->finish();
        QVERIFY(run(QStringLiteral("Cut")).ok);
    }

    void previewInputNeedsAValidInput()
    {
        QVERIFY(runWithInput(QStringLiteral("PreviewInput"), QStringLiteral("id:5")).ok);
        QCOMPARE(switcher->previewId(), 5);
        QVERIFY(!run(QStringLiteral("PreviewInput")).ok);
        const ApiResult missing = runWithInput(QStringLiteral("PreviewInput"), QStringLiteral("Inexistente"));
        QVERIFY(!missing.ok);
        QVERIFY(missing.error.contains(QStringLiteral("Inexistente")));
        QCOMPARE(switcher->previewId(), 5);
    }

    void cutDirectKeepsThePreview()
    {
        QVERIFY(runWithInput(QStringLiteral("CutDirect"), QStringLiteral("6")).ok);
        QCOMPARE(switcher->programId(), 6);
        QCOMPARE(switcher->previewId(), 4);
        QVERIFY(!runWithInput(QStringLiteral("CutDirect"), QStringLiteral("42")).ok);
    }

    void overlayToggles()
    {
        QVERIFY(runWithInput(QStringLiteral("OverlayInput1"), QStringLiteral("9")).ok);
        QCOMPARE(overlays->channels()[0], 9);
        QVERIFY(runWithInput(QStringLiteral("OverlayInput1"), QStringLiteral("9")).ok);
        QCOMPARE(overlays->channels()[0], NoInput);
        // Sem input: o do preview.
        QVERIFY(run(QStringLiteral("OverlayInput2")).ok);
        QCOMPARE(overlays->channels()[1], 4);
        QVERIFY(!runWithInput(QStringLiteral("OverlayInput3"), QStringLiteral("99")).ok);
    }

    void overlayInAndOut()
    {
        QVERIFY(runWithInput(QStringLiteral("OverlayInput3In"), QStringLiteral("5")).ok);
        QVERIFY(runWithInput(QStringLiteral("OverlayInput3In"), QStringLiteral("5")).ok);
        QCOMPARE(overlays->channels()[2], 5);
        QVERIFY(runWithInput(QStringLiteral("OverlayInput3In"), QStringLiteral("9")).ok);
        QCOMPARE(overlays->channels()[2], 9);
        QVERIFY(run(QStringLiteral("OverlayInput3Out")).ok);
        QVERIFY(run(QStringLiteral("OverlayInput3Out")).ok);
        QCOMPARE(overlays->channels()[2], NoInput);
    }

    void overlayAllOff()
    {
        run(QStringLiteral("OverlayInput1In"), {{QStringLiteral("input"), QStringLiteral("5")}});
        run(QStringLiteral("OverlayInput3In"), {{QStringLiteral("input"), QStringLiteral("9")}});
        QVERIFY(run(QStringLiteral("OverlayInputAllOff")).ok);
        for (InputId channel : overlays->channels())
            QCOMPARE(channel, NoInput);
    }

    // O 4clip tem 3 canais; integrações feitas com 4 recebem o motivo, não "função desconhecida".
    void fourthOverlayIsRefusedWithReason()
    {
        for (const QString &name : {QStringLiteral("OverlayInput4"), QStringLiteral("OverlayInput4In"),
                                    QStringLiteral("OverlayInput4Out")}) {
            const ApiResult result = runWithInput(name, QStringLiteral("9"));
            QVERIFY2(!result.ok, qPrintable(name));
            QVERIFY2(!result.isForbidden(), qPrintable(name));
            QVERIFY2(result.error.contains(QStringLiteral("overlay 4")), qPrintable(result.error));
            QVERIFY2(!result.error.contains(QStringLiteral("desconhecida")), qPrintable(result.error));
        }
        for (InputId channel : overlays->channels())
            QCOMPARE(channel, NoInput);
        QVERIFY(!run(QStringLiteral("OverlayInput5In")).error.isEmpty());
    }

    void fadeToBlackToggles()
    {
        QVERIFY(run(QStringLiteral("FadeToBlack")).ok);
        QVERIFY(switcher->fadeToBlack());
        QVERIFY(run(QStringLiteral("FadeToBlack")).ok);
        QVERIFY(!switcher->fadeToBlack());
    }

    void recordingStartsAndStopsWithoutConfirmation()
    {
        QVERIFY(run(QStringLiteral("StartRecording")).ok);
        QVERIFY(output->recording());
        QVERIFY(run(QStringLiteral("StartRecording")).ok); // já gravando: nada muda
        QVERIFY(output->recording());
        QVERIFY(run(QStringLiteral("StopRecording")).ok);
        QVERIFY(!output->recording());
        QVERIFY(run(QStringLiteral("StopRecording")).ok);
    }

    void streamingRefusalBecomesTheError()
    {
        const ApiResult result = run(QStringLiteral("StartStreaming"));
        QVERIFY(!result.ok);
        QVERIFY(!result.error.isEmpty());
        QVERIFY(!engine->streaming);
        QVERIFY(run(QStringLiteral("StopStreaming")).ok);
    }

    void nextAndPreviousItem()
    {
        QVERIFY(runWithInput(QStringLiteral("NextItem"), QStringLiteral("7")).ok);
        QVERIFY(runWithInput(QStringLiteral("PreviousItem"), QStringLiteral("id:8")).ok);
        QCOMPARE(engine->sequenceSteps.size(), 2);
        QCOMPARE(engine->sequenceSteps.at(0), qMakePair(7, +1));
        QCOMPARE(engine->sequenceSteps.at(1), qMakePair(8, -1));
        // Sem input: o do program.
        runWithInput(QStringLiteral("CutDirect"), QStringLiteral("8"));
        QVERIFY(run(QStringLiteral("NextItem")).ok);
        QCOMPARE(engine->sequenceSteps.constLast(), qMakePair(8, +1));
    }

    void multiCorderStartsStopsAndExplainsRefusal()
    {
        ApiResult result = run(QStringLiteral("StartMultiCorder"));
        QVERIFY(!result.ok);
        QVERIFY(result.error.contains(QStringLiteral("MultiCorder")));
        multiCorder->setMarked(1, true);
        QVERIFY(run(QStringLiteral("startmulticorder")).ok);
        QVERIFY(multiCorder->active());
        QCOMPARE(state->state().value(QStringLiteral("multiCorder")).toBool(), true);
        QVERIFY(run(QStringLiteral("StopMultiCorder")).ok);
        QVERIFY(!multiCorder->active());
    }

    void saveReplayNeedsTheBuffer()
    {
        QVERIFY(!run(QStringLiteral("SaveReplay")).ok);
        recording->update({{QStringLiteral("replayEnabled"), true}});
        QCOMPARE(state->state().value(QStringLiteral("replay")).toBool(), true);
        QVERIFY(run(QStringLiteral("SaveReplay")).ok);
        QCOMPARE(engine->replaySaves.size(), 1);
    }

    void multiCorderAndReplayEvents()
    {
        QSignalSpy spy(state, &ApiState::eventOccurred);
        recording->update({{QStringLiteral("replayEnabled"), true}});
        multiCorder->setMarked(1, true);
        run(QStringLiteral("StartMultiCorder"));
        QCOMPARE(eventNames(spy), (QStringList{QStringLiteral("replay"), QStringLiteral("multiCorder")}));
    }

    void stateDescribesTheSwitcher()
    {
        runWithInput(QStringLiteral("OverlayInput2In"), QStringLiteral("9"));
        const QJsonObject json = state->state();
        QCOMPARE(json.value(QStringLiteral("program")).toObject().value(QStringLiteral("id")).toInt(), 1);
        QCOMPARE(json.value(QStringLiteral("preview")).toObject().value(QStringLiteral("number")).toInt(), 4);
        const QJsonArray overlayList = json.value(QStringLiteral("overlays")).toArray();
        QCOMPARE(overlayList.size(), OverlayChannelCount);
        QVERIFY(overlayList.at(0).isNull());
        QCOMPARE(overlayList.at(1).toObject().value(QStringLiteral("name")).toString(), QStringLiteral("Logo da igreja"));
        QCOMPARE(json.value(QStringLiteral("ftb")).toBool(), false);
        QCOMPARE(json.value(QStringLiteral("recording")).toBool(), false);
        const QJsonArray list = json.value(QStringLiteral("inputs")).toArray();
        QCOMPARE(list.size(), inputs->count());
        QCOMPARE(list.at(0).toObject().value(QStringLiteral("kind")).toString(), QStringLiteral("camera"));
        QCOMPARE(list.at(0).toObject().value(QStringLiteral("state")).toString(), QStringLiteral("program"));
        QCOMPARE(list.at(3).toObject().value(QStringLiteral("state")).toString(), QStringLiteral("preview"));
        QCOMPARE(list.at(8).toObject().value(QStringLiteral("state")).toString(), QStringLiteral("program"));
        QCOMPARE(list.at(1).toObject().value(QStringLiteral("state")).toString(), QStringLiteral("off"));
    }

    void eventsOnlyWhenSomethingChanges()
    {
        QSignalSpy spy(state, &ApiState::eventOccurred);
        run(QStringLiteral("Cut"));
        QCOMPARE(eventNames(spy), (QStringList{QStringLiteral("program"), QStringLiteral("preview")}));
        const QJsonObject program = spy.at(0).at(1).toJsonObject();
        QCOMPARE(program.value(QStringLiteral("input")).toObject().value(QStringLiteral("id")).toInt(), 4);

        spy.clear();
        runWithInput(QStringLiteral("PreviewInput"), QStringLiteral("1")); // já está no preview
        runWithInput(QStringLiteral("OverlayInput1Out"), QStringLiteral("1")); // canal já vazio
        QVERIFY(spy.isEmpty());

        run(QStringLiteral("FadeToBlack"));
        run(QStringLiteral("StartRecording"));
        runWithInput(QStringLiteral("OverlayInput1In"), QStringLiteral("9"));
        QCOMPARE(eventNames(spy),
                 (QStringList{QStringLiteral("ftb"), QStringLiteral("recording"), QStringLiteral("overlays")}));
        QCOMPARE(spy.at(0).at(1).toJsonObject().value(QStringLiteral("active")).toBool(), true);
    }

    void inputsEventWhenTheListChanges()
    {
        QSignalSpy spy(state, &ApiState::eventOccurred);
        Input renamed = inputs->inputs().at(1);
        renamed.name = QStringLiteral("Câmera Lateral");
        inputs->replace(renamed);
        QCOMPARE(eventNames(spy), QStringList{QStringLiteral("inputs")});
        const QJsonArray list = spy.at(0).at(1).toJsonObject().value(QStringLiteral("inputs")).toArray();
        QCOMPARE(list.at(1).toObject().value(QStringLiteral("name")).toString(), QStringLiteral("Câmera Lateral"));

        spy.clear();
        inputs->setMediaStatus(7, 1000, 5000, 1); // posição de mídia não é evento
        QVERIFY(spy.isEmpty());
        inputs->move(9, 0); // muda os números: program e preview também mudam
        QVERIFY(eventNames(spy).contains(QStringLiteral("inputs")));
    }

    void protocolAnswersFunctionsAndState()
    {
        ApiProtocol protocol(functions, state);
        const QJsonObject result = protocol.reply(
            R"({"type":"function","id":"7","name":"PreviewInput","params":{"Input":2}})", allApiPermissions());
        QCOMPARE(result.value(QStringLiteral("type")).toString(), QStringLiteral("result"));
        QCOMPARE(result.value(QStringLiteral("id")).toString(), QStringLiteral("7"));
        QCOMPARE(result.value(QStringLiteral("ok")).toBool(), true);
        QCOMPARE(switcher->previewId(), 2);

        const QJsonObject answer = protocol.reply(R"({"type":"state","id":8})", allApiPermissions());
        QCOMPARE(answer.value(QStringLiteral("id")).toInt(), 8);
        QVERIFY(answer.value(QStringLiteral("state")).toObject().contains(QStringLiteral("inputs")));
    }

    // Bug: input vazio era tratado como ausente e a função agia no preview/program ao vivo.
    void emptyInputFailsInsteadOfUsingThePreview_data()
    {
        QTest::addColumn<QString>("function");
        QTest::newRow("Cut") << QStringLiteral("Cut");
        QTest::newRow("QuickPlay") << QStringLiteral("QuickPlay");
        QTest::newRow("OverlayInput1") << QStringLiteral("OverlayInput1");
        QTest::newRow("OverlayInput2In") << QStringLiteral("OverlayInput2In");
        QTest::newRow("NextItem") << QStringLiteral("NextItem");
        QTest::newRow("FirstItem") << QStringLiteral("FirstItem");
    }

    void emptyInputFailsInsteadOfUsingThePreview()
    {
        QFETCH(QString, function);
        const ApiResult result = runWithInput(function, QStringLiteral("  "));
        QVERIFY(!result.ok);
        QVERIFY(!result.error.isEmpty());
        QCOMPARE(switcher->programId(), 1);
        QCOMPARE(switcher->previewId(), 4);
        for (const InputId channel : overlays->channels())
            QCOMPARE(channel, NoInput);
    }

    // Bug: objeto, lista ou null em "input" (o formato que o state devolve) cortava o preview.
    void protocolRefusesParamsThatAreNotScalars_data()
    {
        QTest::addColumn<QByteArray>("message");
        QTest::newRow("input objeto") << QByteArray(R"({"type":"function","id":"9","name":"Cut","params":{"input":{"id":3}}})");
        QTest::newRow("input lista") << QByteArray(R"({"type":"function","id":"9","name":"Cut","params":{"input":[3]}})");
        QTest::newRow("input null") << QByteArray(R"({"type":"function","id":"9","name":"Cut","params":{"input":null}})");
        QTest::newRow("params texto") << QByteArray(R"({"type":"function","id":"9","name":"Cut","params":"3"})");
    }

    void protocolRefusesParamsThatAreNotScalars()
    {
        QFETCH(QByteArray, message);
        ApiProtocol protocol(functions, state);
        const QJsonObject reply = protocol.reply(message, allApiPermissions());
        QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("error"));
        QCOMPARE(reply.value(QStringLiteral("code")).toString(), QStringLiteral("invalid_params"));
        QCOMPARE(reply.value(QStringLiteral("id")).toString(), QStringLiteral("9"));
        QCOMPARE(switcher->programId(), 1);
        QCOMPARE(switcher->previewId(), 4);
    }

    void protocolAcceptsMissingOrNullParams()
    {
        ApiProtocol protocol(functions, state);
        QVERIFY(protocol.reply(R"({"type":"function","name":"FadeToBlack"})", allApiPermissions()).value(QStringLiteral("ok")).toBool());
        QVERIFY(protocol.reply(R"({"type":"function","name":"FadeToBlack","params":null})", allApiPermissions()).value(QStringLiteral("ok")).toBool());
    }

    void protocolRejectsBadMessages()
    {
        ApiProtocol protocol(functions, state);
        QCOMPARE(protocol.reply("{nope", allApiPermissions()).value(QStringLiteral("code")).toString(), QStringLiteral("invalid_json"));
        QCOMPARE(protocol.reply("[1,2]", allApiPermissions()).value(QStringLiteral("code")).toString(), QStringLiteral("invalid_json"));
        const QJsonObject unknown = protocol.reply(R"({"type":"dance","id":"x"})", allApiPermissions());
        QCOMPARE(unknown.value(QStringLiteral("type")).toString(), QStringLiteral("error"));
        QCOMPARE(unknown.value(QStringLiteral("code")).toString(), QStringLiteral("unknown_type"));
        QCOMPARE(unknown.value(QStringLiteral("id")).toString(), QStringLiteral("x"));
    }
};

QTEST_MAIN(TestApiFunctions)
#include "tst_apifunctions.moc"
