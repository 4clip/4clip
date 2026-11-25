#include "ObsWsBatch.h"
#include "ObsWsMessages.h"
#include "ObsWsNames.h"
#include "ObsWsRequests.h"
#include "ObsWsTestRig.h"

#include <QElapsedTimer>
#include <QTest>

using namespace fourclip;
using namespace Qt::StringLiterals;
using fourclip::test::ObsWsTestRig;

namespace {

using Status = ObsWs::RequestStatus;

QJsonObject object(std::initializer_list<QPair<QString, QJsonValue>> fields)
{
    return QJsonObject(fields);
}

} // namespace

// O protocolo obs-websocket sem rede: autenticação, mensagens, nomes e a tabela de pedidos.
class TestObsWebSocketProtocol : public QObject
{
    Q_OBJECT

private:
    ObsWsTestRig *rig = nullptr;
    std::unique_ptr<ObsWsRequests> requests;

    ObsWsResult run(const QString &type, const QJsonObject &data = {}, ApiPermissions granted = allApiPermissions())
    {
        const QJsonValue requestData = data.isEmpty() ? QJsonValue() : QJsonValue(data);
        return requests->run(type, requestData, {granted, 0, 0});
    }

    QString sceneUuid(InputId id) const { return ObsWsNames::uuid(QStringLiteral("input:%1").arg(id)); }

private slots:
    void init()
    {
        rig = new ObsWsTestRig;
        requests = std::make_unique<ObsWsRequests>(
            ObsWsRequests::Parts{rig->api.functions.get(), rig->targets(), rig->audio, nullptr});
    }

    void cleanup()
    {
        requests.reset();
        delete rig;
    }

    void authenticationMatchesTheOfficialFormula()
    {
        const QString salt = QStringLiteral("c2FsdHNhbHRzYWx0c2FsdA==");
        const QString challenge = QStringLiteral("Y2hhbGxlbmdlY2hhbGxlbmdl");
        const QByteArray secret = ObsWsAuth::secret(QStringLiteral("stk_testtoken"), salt);
        QCOMPARE(secret, QByteArray("oTKxPKoqa4WaltqJNk4AEm0ri18RM+Vxlzx5W+9mEMA="));
        QCOMPARE(ObsWsAuth::response(secret, challenge), QByteArray("M+wsMKJVV5wgjCq2x78Qgga+aDMC5iGTJ73/hOMkwNU="));
        QCOMPARE(QByteArray::fromBase64(ObsWsAuth::randomText().toLatin1()).size(), ObsWsAuth::RandomBytes);
        QVERIFY(ObsWsAuth::randomText() != ObsWsAuth::randomText());
    }

    void messagesAreValidatedWithTheProtocolCloseCodes_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<int>("closeCode");
        QTest::newRow("não é JSON") << QStringLiteral("oi") << int(ObsWs::CloseCode::MessageDecodeError);
        QTest::newRow("array") << QStringLiteral("[1]") << int(ObsWs::CloseCode::MessageDecodeError);
        QTest::newRow("sem d") << QStringLiteral(R"({"op":6})") << int(ObsWs::CloseCode::MissingDataField);
        QTest::newRow("op texto") << QStringLiteral(R"({"op":"6","d":{}})") << int(ObsWs::CloseCode::InvalidDataFieldType);
        QTest::newRow("op quebrado") << QStringLiteral(R"({"op":6.5,"d":{}})") << int(ObsWs::CloseCode::InvalidDataFieldType);
        QTest::newRow("d não objeto") << QStringLiteral(R"({"op":6,"d":[]})") << int(ObsWs::CloseCode::InvalidDataFieldType);
        QTest::newRow("op do servidor") << QStringLiteral(R"({"op":0,"d":{}})") << int(ObsWs::CloseCode::UnknownOpCode);
        QTest::newRow("op 42") << QStringLiteral(R"({"op":42,"d":{}})") << int(ObsWs::CloseCode::UnknownOpCode);
    }

    void messagesAreValidatedWithTheProtocolCloseCodes()
    {
        QFETCH(QString, text);
        QFETCH(int, closeCode);
        const ObsWsParsed parsed = ObsWsMessages::parse(text);
        QVERIFY(!parsed.message);
        QCOMPARE(int(parsed.closeCode), closeCode);
        QVERIFY(!parsed.reason.isEmpty());
    }

    void validMessageIsParsed()
    {
        const ObsWsParsed parsed = ObsWsMessages::parse(QStringLiteral(R"({"op":6,"d":{"requestType":"GetVersion"}})"));
        QVERIFY(parsed.message);
        QCOMPARE(parsed.message->op, ObsWs::OpCode::Request);
        QCOMPARE(parsed.message->data.value(QStringLiteral("requestType")).toString(), QStringLiteral("GetVersion"));
    }

    void identifyRequiresRpcVersionOneAndAuthentication()
    {
        const auto codeOf = [](const QJsonObject &data) {
            const ObsWsIdentify asked = ObsWsMessages::identify(data);
            return asked.error ? int(*asked.error) : 0;
        };
        QCOMPARE(codeOf({{QStringLiteral("authentication"), QStringLiteral("x")}}), int(ObsWs::CloseCode::MissingDataField));
        QCOMPARE(codeOf({{QStringLiteral("rpcVersion"), 2}, {QStringLiteral("authentication"), QStringLiteral("x")}}),
                 int(ObsWs::CloseCode::UnsupportedRpcVersion));
        QCOMPARE(codeOf({{QStringLiteral("rpcVersion"), 1}}), int(ObsWs::CloseCode::AuthenticationFailed));
        QCOMPARE(codeOf({{QStringLiteral("rpcVersion"), 1}, {QStringLiteral("authentication"), 3}}),
                 int(ObsWs::CloseCode::InvalidDataFieldType));
        QCOMPARE(codeOf({{QStringLiteral("rpcVersion"), 1},
                         {QStringLiteral("authentication"), QStringLiteral("x")},
                         {QStringLiteral("eventSubscriptions"), QStringLiteral("all")}}),
                 int(ObsWs::CloseCode::InvalidDataFieldType));
        const ObsWsIdentify ok = ObsWsMessages::identify({{QStringLiteral("rpcVersion"), 1}, {QStringLiteral("authentication"), QStringLiteral("x")}});
        QVERIFY(!ok.error);
        QCOMPARE(ok.authentication, QByteArray("x"));
        QVERIFY(!ok.subscriptions);
    }

    void repeatedNamesGetTheirNumberAndUuidsAreStable()
    {
        Project demo = makeDemoProject();
        demo.inputs[2].name = demo.inputs[0].name; // terceiro input com o nome do primeiro
        rig->api.inputs->setInputs(demo.inputs);
        const ObsWsNames names = ObsWsNames::scenes(*rig->api.inputs);
        QCOMPARE(names.at(0)->name, demo.inputs[0].name);
        QCOMPARE(names.at(2)->name, QStringLiteral("%1 (3)").arg(demo.inputs[0].name));
        QCOMPARE(names.at(2)->uuid, sceneUuid(demo.inputs[2].id));
        QCOMPARE(sceneUuid(5), ObsWsNames::uuid(QStringLiteral("input:5")));
        QVERIFY(sceneUuid(5) != sceneUuid(6));
        QVERIFY(!sceneUuid(5).startsWith(QLatin1Char('{')));
        QCOMPARE(names.find({}, names.at(2)->uuid), 2);
        QCOMPARE(names.find(names.at(2)->name, {}), 2);
        QCOMPARE(names.find(QStringLiteral("não existe"), {}), -1);
    }

    void sceneListFollowsObsOrder()
    {
        const ObsWsResult result = run(QStringLiteral("GetSceneList"));
        QVERIFY(result.ok());
        const QJsonArray scenes = result.data.value(QStringLiteral("scenes")).toArray();
        QCOMPARE(scenes.size(), rig->api.inputs->count());
        const QJsonObject last = scenes.last().toObject();
        QCOMPARE(last.value(QStringLiteral("sceneName")).toString(), rig->api.inputs->inputs().first().name);
        QCOMPARE(last.value(QStringLiteral("sceneIndex")).toInt(), scenes.size() - 1);
        QCOMPARE(result.data.value(QStringLiteral("currentProgramSceneUuid")).toString(), sceneUuid(1));
        QCOMPARE(result.data.value(QStringLiteral("currentPreviewSceneUuid")).toString(), sceneUuid(4));
    }

    void currentSceneIsEmptyTextWithoutInput()
    {
        rig->api.switcher->reset(NoInput, NoInput);
        const ObsWsResult result = run(QStringLiteral("GetCurrentProgramScene"));
        QVERIFY(result.data.value(QStringLiteral("sceneName")).isString());
        QCOMPARE(result.data.value(QStringLiteral("sceneName")).toString(), QString());
        QVERIFY(result.data.value(QStringLiteral("currentProgramSceneUuid")).isString());
        const ObsWsResult list = run(QStringLiteral("GetSceneList"));
        QVERIFY(list.data.value(QStringLiteral("currentProgramSceneName")).isString());
        QVERIFY(list.data.value(QStringLiteral("currentPreviewSceneUuid")).isString());
    }

    void repeatedNamesNeverCollideWithRealNames_data()
    {
        QTest::addColumn<QStringList>("names");
        QTest::addColumn<QStringList>("expected");
        QTest::newRow("sufixo já usado antes") << QStringList{u"Cam"_s, u"Cam (3)"_s, u"Cam"_s}
                                               << QStringList{u"Cam"_s, u"Cam (3)"_s, u"Cam (4)"_s};
        QTest::newRow("sufixo usado depois") << QStringList{u"Cam"_s, u"Cam"_s, u"Cam (2)"_s}
                                             << QStringList{u"Cam"_s, u"Cam (3)"_s, u"Cam (2)"_s};
        QTest::newRow("três iguais") << QStringList{u"Cam"_s, u"Cam"_s, u"Cam"_s}
                                     << QStringList{u"Cam"_s, u"Cam (2)"_s, u"Cam (3)"_s};
    }

    void repeatedNamesNeverCollideWithRealNames()
    {
        QFETCH(QStringList, names);
        QFETCH(QStringList, expected);
        Project demo = makeDemoProject();
        demo.inputs.resize(names.size());
        for (qsizetype i = 0; i < names.size(); ++i)
            demo.inputs[i].name = names.at(i);
        rig->api.inputs->setInputs(demo.inputs);
        const ObsWsNames scenes = ObsWsNames::scenes(*rig->api.inputs);
        for (qsizetype i = 0; i < expected.size(); ++i) {
            QCOMPARE(scenes.at(int(i))->name, expected.at(i));
            QCOMPARE(scenes.find(expected.at(i), {}), int(i));
        }
    }

    void setProgramSceneCutsByNameOrUuid()
    {
        const QString name = rig->api.inputs->find(3)->name;
        QVERIFY(run(QStringLiteral("SetCurrentProgramScene"), {{QStringLiteral("sceneName"), name}}).ok());
        QCOMPARE(rig->api.switcher->programId(), 3);
        // Os dois vieram: o uuid vence.
        QVERIFY(run(QStringLiteral("SetCurrentProgramScene"),
                    {{QStringLiteral("sceneName"), name}, {QStringLiteral("sceneUuid"), sceneUuid(2)}})
                    .ok());
        QCOMPARE(rig->api.switcher->programId(), 2);
        QCOMPARE(run(QStringLiteral("GetCurrentProgramScene")).data.value(QStringLiteral("sceneUuid")).toString(),
                 sceneUuid(2));
    }

    void setPreviewSceneAndTransition()
    {
        QVERIFY(run(QStringLiteral("SetCurrentPreviewScene"), {{QStringLiteral("sceneUuid"), sceneUuid(5)}}).ok());
        QCOMPARE(rig->api.switcher->previewId(), 5);
        QVERIFY(run(QStringLiteral("TriggerStudioModeTransition")).ok());
        rig->api.engine->finish();
        QCOMPARE(rig->api.switcher->programId(), 5);
    }

    void sceneFieldsAreValidated_data()
    {
        QTest::addColumn<QJsonObject>("data");
        QTest::addColumn<int>("code");
        QTest::newRow("sem requestData") << QJsonObject() << int(Status::MissingRequestData);
        QTest::newRow("sem cena") << object({{QStringLiteral("x"), 1}}) << int(Status::MissingRequestField);
        QTest::newRow("tipo errado") << object({{QStringLiteral("sceneName"), 3}}) << int(Status::InvalidRequestFieldType);
        QTest::newRow("vazio") << object({{QStringLiteral("sceneName"), QString()}}) << int(Status::RequestFieldEmpty);
        QTest::newRow("não existe") << object({{QStringLiteral("sceneName"), QStringLiteral("Nada")}})
                                    << int(Status::ResourceNotFound);
    }

    void sceneFieldsAreValidated()
    {
        QFETCH(QJsonObject, data);
        QFETCH(int, code);
        const ObsWsResult result = run(QStringLiteral("SetCurrentProgramScene"), data);
        QCOMPARE(int(result.code), code);
        QVERIFY(!result.comment.isEmpty());
        QCOMPARE(rig->api.switcher->programId(), 1);
    }

    void unknownRequestAndMissingPermission()
    {
        QCOMPARE(run(QStringLiteral("GetSourceScreenshot")).code, Status::UnknownRequestType);
        QCOMPARE(run(QStringLiteral("getversion")).code, Status::UnknownRequestType); // maiúsculas contam
        const ObsWsResult forbidden = run(QStringLiteral("SetCurrentProgramScene"),
                                          {{QStringLiteral("sceneUuid"), sceneUuid(3)}}, ApiPermission::Read);
        QCOMPARE(forbidden.code, Status::CannotAct);
        QVERIFY(forbidden.comment.contains(QStringLiteral("inputs")));
        QCOMPARE(rig->api.switcher->programId(), 1);
        QCOMPARE(run(QStringLiteral("GetVersion"), {}, ApiPermissions()).code, Status::CannotAct);
    }

    void versionListsTheRequests()
    {
        const ObsWsResult result = run(QStringLiteral("GetVersion"));
        QCOMPARE(result.data.value(QStringLiteral("rpcVersion")).toInt(), 1);
        QCOMPARE(result.data.value(QStringLiteral("obsWebSocketVersion")).toString(), QString(ObsWs::ObsWebSocketVersion));
        const QJsonArray available = result.data.value(QStringLiteral("availableRequests")).toArray();
        QVERIFY(available.contains(QStringLiteral("SetCurrentProgramScene")));
        QVERIFY(available.contains(QStringLiteral("SetInputVolume")));
        QCOMPARE(available.size(), requests->names().size());
        QVERIFY(run(QStringLiteral("GetStudioModeEnabled")).data.value(QStringLiteral("studioModeEnabled")).toBool());
        QCOMPARE(run(QStringLiteral("Sleep")).code, Status::UnsupportedRequestBatchExecutionType);
    }

    void statsOnlyBringWhatTheFourclipMeasures()
    {
        const ObsWsResult result = requests->run(QStringLiteral("GetStats"), {}, {allApiPermissions(), 7, 3});
        QCOMPARE(result.data.value(QStringLiteral("webSocketSessionIncomingMessages")).toInt(), 7);
        QCOMPARE(result.data.value(QStringLiteral("webSocketSessionOutgoingMessages")).toInt(), 3);
        QVERIFY(!result.data.contains(QStringLiteral("activeFps"))); // sem PerformanceStats
        QVERIFY(!result.data.contains(QStringLiteral("memoryUsage")));
    }

    void recordStartsStopsAndRefusesTwice()
    {
        QCOMPARE(run(QStringLiteral("StopRecord")).code, Status::OutputNotRunning);
        QVERIFY(run(QStringLiteral("StartRecord")).ok());
        QVERIFY(rig->api.output->recording());
        QCOMPARE(run(QStringLiteral("StartRecord")).code, Status::OutputRunning);
        const ObsWsResult status = run(QStringLiteral("GetRecordStatus"));
        QVERIFY(status.data.value(QStringLiteral("outputActive")).toBool());
        QCOMPARE(status.data.value(QStringLiteral("outputTimecode")).toString(), QStringLiteral("00:00:00.000"));
        QVERIFY(!status.data.contains(QStringLiteral("outputBytes")));
        const ObsWsResult stopped = run(QStringLiteral("StopRecord"));
        QVERIFY(stopped.ok());
        QVERIFY(stopped.data.value(QStringLiteral("outputPath")).toString().startsWith(rig->api.dir.path()));
        QVERIFY(!rig->api.output->recording());
        const ObsWsResult toggled = run(QStringLiteral("ToggleRecord"));
        QVERIFY(toggled.data.value(QStringLiteral("outputActive")).toBool());
        QCOMPARE(run(QStringLiteral("StartRecord"), {}, ApiPermission::Read).code, Status::CannotAct);
    }

    void streamFailureBecomesProcessingFailed()
    {
        QCOMPARE(run(QStringLiteral("StopStream")).code, Status::OutputNotRunning);
        const ObsWsResult result = run(QStringLiteral("StartStream")); // sem destino configurado
        QCOMPARE(result.code, Status::RequestProcessingFailed);
        QVERIFY(!result.comment.isEmpty());
        QVERIFY(!run(QStringLiteral("GetStreamStatus")).data.value(QStringLiteral("outputActive")).toBool());
    }

    void audioInputsAreTheMixerChannels()
    {
        const QJsonArray inputs = run(QStringLiteral("GetInputList")).data.value(QStringLiteral("inputs")).toArray();
        QCOMPARE(inputs.size(), rig->audio->rowCount());
        QCOMPARE(inputs.at(1).toObject().value(QStringLiteral("inputName")).toString(), QStringLiteral("Mic Púlpito"));
        QCOMPARE(inputs.at(1).toObject().value(QStringLiteral("inputUuid")).toString(), ObsWsNames::uuid(QStringLiteral("audio:1")));
        QVERIFY(run(QStringLiteral("GetInputList"), {{QStringLiteral("inputKind"), QStringLiteral("ffmpeg_source")}})
                    .data.value(QStringLiteral("inputs")).toArray().isEmpty());
    }

    void muteIsSetToggledAndRead()
    {
        const QJsonObject mic{{QStringLiteral("inputName"), QStringLiteral("Mic Púlpito")}};
        QVERIFY(!run(QStringLiteral("GetInputMute"), mic).data.value(QStringLiteral("inputMuted")).toBool());
        QJsonObject mute = mic;
        mute.insert(QStringLiteral("inputMuted"), true);
        QVERIFY(run(QStringLiteral("SetInputMute"), mute).ok());
        QVERIFY(run(QStringLiteral("SetInputMute"), mute).ok()); // já mudo: continua
        QVERIFY(rig->audio->data(rig->audio->index(1), AudioModel::MutedRole).toBool());
        QVERIFY(!run(QStringLiteral("ToggleInputMute"), mic).data.value(QStringLiteral("inputMuted")).toBool());
        QCOMPARE(run(QStringLiteral("ToggleInputMute"), mic, ApiPermission::Read).code, Status::CannotAct);
        mute.insert(QStringLiteral("inputMuted"), QStringLiteral("sim"));
        QCOMPARE(run(QStringLiteral("SetInputMute"), mute).code, Status::InvalidRequestFieldType);
        QCOMPARE(run(QStringLiteral("GetInputMute"), {{QStringLiteral("inputName"), QStringLiteral("Bateria")}}).code,
                 Status::ResourceNotFound);
    }

    void volumeAcceptsOneFieldInObsRangesAndClampsToTheFader()
    {
        const auto volume = [this](const QString &key, double value) {
            return run(QStringLiteral("SetInputVolume"), {{QStringLiteral("inputName"), QStringLiteral("Mic Coral")}, {key, value}});
        };
        const auto db = [this] { return rig->audio->data(rig->audio->index(2), AudioModel::VolumeDbRole).toDouble(); };
        QVERIFY(volume(QStringLiteral("inputVolumeDb"), -12.0).ok());
        QCOMPARE(db(), -12.0);
        QVERIFY(volume(QStringLiteral("inputVolumeMul"), 1.0).ok());
        QCOMPARE(db(), 0.0);
        QVERIFY(volume(QStringLiteral("inputVolumeDb"), 20.0).ok()); // OBS aceita, o fader vai até MaxDb
        QCOMPARE(db(), AudioModel::MaxDb);
        QVERIFY(volume(QStringLiteral("inputVolumeMul"), 0.0).ok());
        QCOMPARE(db(), AudioModel::MinDb);
        QCOMPARE(volume(QStringLiteral("inputVolumeDb"), 30.0).code, Status::RequestFieldOutOfRange);
        QCOMPARE(volume(QStringLiteral("inputVolumeMul"), 21.0).code, Status::RequestFieldOutOfRange);
        QCOMPARE(run(QStringLiteral("SetInputVolume"), {{QStringLiteral("inputName"), QStringLiteral("Mic Coral")},
                                                       {QStringLiteral("inputVolumeDb"), 0},
                                                       {QStringLiteral("inputVolumeMul"), 1}})
                     .code,
                 Status::TooManyRequestFields);
        QCOMPARE(run(QStringLiteral("SetInputVolume"), {{QStringLiteral("inputName"), QStringLiteral("Mic Coral")}}).code,
                 Status::MissingRequestField);
        const ObsWsResult read = run(QStringLiteral("GetInputVolume"), {{QStringLiteral("inputName"), QStringLiteral("Master")}});
        QCOMPARE(read.data.value(QStringLiteral("inputVolumeDb")).toDouble(), -4.2);
        QVERIFY(qAbs(read.data.value(QStringLiteral("inputVolumeMul")).toDouble() - std::pow(10.0, -4.2 / 20)) < 1e-9);
    }

    void withoutMixerThereAreNoAudioInputs()
    {
        ObsWsRequests bare({rig->api.functions.get(), rig->targets(), nullptr, nullptr});
        const ObsWsCall call{allApiPermissions(), 0, 0};
        QVERIFY(bare.run(QStringLiteral("GetInputList"), {}, call).data.value(QStringLiteral("inputs")).toArray().isEmpty());
        QCOMPARE(bare.run(QStringLiteral("GetInputMute"), QJsonObject{{QStringLiteral("inputName"), QStringLiteral("Master")}}, call).code,
                 Status::ResourceNotFound);
    }

    void batchValidation()
    {
        const auto codeOf = [](const QJsonObject &data) {
            const auto invalid = ObsWsBatch::validate(data);
            return invalid ? int(invalid->code) : 0;
        };
        const QJsonObject base{{QStringLiteral("requestId"), QStringLiteral("b")}, {QStringLiteral("requests"), QJsonArray()}};
        QCOMPARE(codeOf(base), 0);
        QCOMPARE(codeOf({{QStringLiteral("requestId"), QStringLiteral("b")}}), int(ObsWs::CloseCode::MissingDataField));
        QJsonObject wrong = base;
        wrong.insert(QStringLiteral("executionType"), -1);
        QCOMPARE(codeOf(wrong), int(ObsWs::CloseCode::InvalidDataFieldValue));
        wrong.insert(QStringLiteral("executionType"), QStringLiteral("0"));
        QCOMPARE(codeOf(wrong), int(ObsWs::CloseCode::InvalidDataFieldType));
        QJsonArray many;
        for (int i = 0; i <= ObsWsBatch::MaxRequests; ++i)
            many.append(QJsonObject{{QStringLiteral("requestType"), QStringLiteral("GetVersion")}});
        QJsonObject tooMany = base;
        tooMany.insert(QStringLiteral("requests"), many);
        QCOMPARE(codeOf(tooMany), int(ObsWs::CloseCode::InvalidDataFieldValue));
    }

    void batchHaltsOnFailureAndSleepsWithoutBlocking()
    {
        const QJsonArray list{
            QJsonObject{{QStringLiteral("requestType"), QStringLiteral("Sleep")},
                        {QStringLiteral("requestData"), QJsonObject{{QStringLiteral("sleepMillis"), 60}}}},
            QJsonObject{{QStringLiteral("requestType"), QStringLiteral("SetCurrentProgramScene")},
                        {QStringLiteral("requestId"), QStringLiteral("x")},
                        {QStringLiteral("requestData"), QJsonObject{{QStringLiteral("sceneName"), QStringLiteral("Nada")}}}},
            QJsonObject{{QStringLiteral("requestType"), QStringLiteral("GetVersion")}},
        };
        const QJsonObject data{{QStringLiteral("requestId"), QStringLiteral("b1")},
                               {QStringLiteral("haltOnFailure"), true},
                               {QStringLiteral("requests"), list}};
        QObject owner;
        auto *batch = new ObsWsBatch({requests.get(), [] { return std::optional<ObsWsCall>(ObsWsCall{allApiPermissions(), 0, 0}); }},
                                     data, &owner);
        QSignalSpy finished(batch, &ObsWsBatch::finished);
        QElapsedTimer clock;
        clock.start();
        batch->start();
        QVERIFY(finished.isEmpty()); // o Sleep não trava
        QVERIFY(finished.wait(ObsWsTestRig::WaitMs));
        QVERIFY2(clock.elapsed() >= 60, qPrintable(QStringLiteral("dormiu %1 ms").arg(clock.elapsed())));
        const QJsonObject response = finished.first().first().toJsonObject();
        QCOMPARE(response.value(QStringLiteral("op")).toInt(), int(ObsWs::OpCode::RequestBatchResponse));
        const QJsonArray results = response.value(QStringLiteral("d")).toObject().value(QStringLiteral("results")).toArray();
        QCOMPARE(results.size(), 2);
        QCOMPARE(ObsWsTestRig::code(results.at(0).toObject()), int(Status::Success));
        QCOMPARE(ObsWsTestRig::code(results.at(1).toObject()), int(Status::ResourceNotFound));
        QCOMPARE(results.at(1).toObject().value(QStringLiteral("requestId")).toString(), QStringLiteral("x"));
    }

    void batchStopsWhenTheConnectionIsGone()
    {
        bool open = true;
        const QJsonObject data{
            {QStringLiteral("requestId"), QStringLiteral("b2")},
            {QStringLiteral("requests"),
             QJsonArray{QJsonObject{{QStringLiteral("requestType"), QStringLiteral("Sleep")},
                                    {QStringLiteral("requestData"), QJsonObject{{QStringLiteral("sleepMillis"), 20}}}},
                        QJsonObject{{QStringLiteral("requestType"), QStringLiteral("SetCurrentProgramScene")},
                                    {QStringLiteral("requestData"), QJsonObject{{QStringLiteral("sceneUuid"), sceneUuid(3)}}}}}},
        };
        QObject owner;
        auto *batch = new ObsWsBatch(
            {requests.get(), [&open] { return open ? std::optional<ObsWsCall>(ObsWsCall{allApiPermissions(), 0, 0}) : std::nullopt; }},
            data, &owner);
        QSignalSpy finished(batch, &ObsWsBatch::finished);
        batch->start();
        open = false;
        QVERIFY(!finished.wait(200));
        QCOMPARE(rig->api.switcher->programId(), 1);
    }

    void serialFrameIsNotSupported()
    {
        const QJsonObject data{{QStringLiteral("requestId"), QStringLiteral("b3")},
                               {QStringLiteral("executionType"), int(ObsWs::BatchExecution::SerialFrame)},
                               {QStringLiteral("requests"), QJsonArray{QJsonObject{{QStringLiteral("requestType"), QStringLiteral("GetVersion")}},
                                                                      QJsonObject{}}}};
        QObject owner;
        auto *batch = new ObsWsBatch({requests.get(), [] { return std::optional<ObsWsCall>(ObsWsCall{allApiPermissions(), 0, 0}); }},
                                     data, &owner);
        QSignalSpy finished(batch, &ObsWsBatch::finished);
        batch->start();
        QCOMPARE(finished.size(), 1);
        const QJsonArray results = finished.first().first().toJsonObject().value(QStringLiteral("d")).toObject().value(QStringLiteral("results")).toArray();
        QCOMPARE(ObsWsTestRig::code(results.at(0).toObject()), int(Status::UnsupportedRequestBatchExecutionType));
        QCOMPARE(ObsWsTestRig::code(results.at(1).toObject()), int(Status::MissingRequestType));
    }
};

QTEST_MAIN(TestObsWebSocketProtocol)
#include "tst_obswebsocketprotocol.moc"
