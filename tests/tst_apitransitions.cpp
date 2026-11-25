#include "ObsWsEvents.h"
#include "ObsWsNames.h"
#include "ObsWsRequests.h"
#include "ObsWsTestRig.h"

#include <QJsonArray>
#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;
using fourclip::test::ObsWsTestRig;

namespace {

using Status = ObsWs::RequestStatus;

TransitionSpec stinger(int durationMs)
{
    TransitionSpec spec = TransitionSpec::of(TransitionKind::Stinger, durationMs);
    spec.stinger.videoPath = QStringLiteral("/midia/stinger.mov");
    return spec;
}

} // namespace

// Os botões de transição pela API (Transition1..4, Stinger1..4, SetTransitionEffect/Duration,
// state e evento "transitions") e pelo obs-websocket (lista, atual, duração e eventos).
// Botões de fábrica: Fade 500, Merge 1000, Wipe 800, Stinger 1200. Program = 1, preview = 4.
class TestApiTransitions : public QObject
{
    Q_OBJECT

private:
    ObsWsTestRig *rig = nullptr;
    std::unique_ptr<ObsWsRequests> requests;

    TransitionsController *transitions() const { return rig->api.transitions; }
    FakeEngine *engine() const { return rig->api.engine; }

    ApiResult run(const QString &name, const ApiParams &params = {}, ApiPermissions granted = allApiPermissions())
    {
        return rig->api.functions->execute(name, params, granted);
    }

    ApiResult runWithValue(const QString &name, const QString &value)
    {
        return run(name, {{QStringLiteral("value"), value}});
    }

    ObsWsResult obs(const QString &type, const QJsonObject &data = {})
    {
        const QJsonValue requestData = data.isEmpty() ? QJsonValue() : QJsonValue(data);
        return requests->run(type, requestData, {allApiPermissions(), 0, 0});
    }

    static QString transitionUuid(const QString &name) { return ObsWsNames::uuid(QStringLiteral("transition:") + name); }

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

    // ---- API (funções do vMix) ----

    void transitionNumberRunsThatButton()
    {
        QVERIFY(run(QStringLiteral("Transition3")).ok);
        QCOMPARE(engine()->startedTransitions.constLast().kind, TransitionKind::Wipe);
        QCOMPARE(engine()->startedTransitions.constLast().durationMs, 800);
        engine()->finish();
        QCOMPARE(rig->api.switcher->programId(), 4);
        QCOMPARE(rig->api.switcher->lastTransition(), QStringLiteral("Wipe"));
    }

    void transitionNumberTakesTheInputParameter()
    {
        QVERIFY(run(QStringLiteral("transition2"), {{QStringLiteral("input"), QStringLiteral("3")}}).ok);
        QCOMPARE(engine()->startedTransitions.constLast().kind, TransitionKind::Merge);
        engine()->finish();
        QCOMPARE(rig->api.switcher->programId(), 3);
        QVERIFY(!run(QStringLiteral("Transition5")).ok); // só há 4 botões
    }

    void stingerNumberIsTheNthStingerButton()
    {
        transitions()->setButton(1, stinger(700));
        QCOMPARE(transitions()->names().at(1), QStringLiteral("Stinger 1"));
        QVERIFY(run(QStringLiteral("Stinger2")).ok);
        QCOMPARE(engine()->startedTransitions.constLast().durationMs, 1200);
        QCOMPARE(rig->api.switcher->lastTransition(), QStringLiteral("Stinger 2"));
        engine()->finish();
        const ApiResult missing = run(QStringLiteral("Stinger3"));
        QVERIFY(!missing.ok);
        QVERIFY(missing.error.contains(QStringLiteral("3")));
    }

    void namedTransitionAcceptsNumberedAndOldNames()
    {
        transitions()->setButton(0, stinger(700));
        // "Stinger" de antes da numeração = o primeiro Stinger.
        QVERIFY(run(QStringLiteral("Transition"), {{QStringLiteral("transition"), QStringLiteral("stinger")}}).ok);
        QCOMPARE(engine()->startedTransitions.constLast().durationMs, 700);
        engine()->finish();
        QVERIFY(run(QStringLiteral("Transition"), {{QStringLiteral("transition"), QStringLiteral("Stinger 2")}}).ok);
        QCOMPARE(engine()->startedTransitions.constLast().durationMs, 1200);
        engine()->finish();
        QVERIFY(!run(QStringLiteral("Transition"), {{QStringLiteral("transition"), QStringLiteral("Fade")}}).ok);
    }

    void setTransitionEffectChangesTheButtonKind()
    {
        QSignalSpy changed(transitions(), &TransitionsController::changed);
        QVERIFY(runWithValue(QStringLiteral("SetTransitionEffect2"), QStringLiteral("stinger")).ok);
        QCOMPARE(transitions()->button(1).kind, TransitionKind::Stinger);
        QCOMPARE(changed.size(), 1);
        const ApiResult unknown = runWithValue(QStringLiteral("SetTransitionEffect2"), QStringLiteral("CubeZoom"));
        QVERIFY(!unknown.ok);
        QVERIFY(unknown.error.contains(QStringLiteral("CubeZoom")));
        QCOMPARE(changed.size(), 1);
    }

    void setTransitionDurationIsClampedAndRefusedOnCut()
    {
        QVERIFY(runWithValue(QStringLiteral("SetTransitionDuration1"), QStringLiteral("1500")).ok);
        QCOMPARE(transitions()->button(0).durationMs, 1500);
        QVERIFY(runWithValue(QStringLiteral("SetTransitionDuration1"), QStringLiteral("999999")).ok);
        QCOMPARE(transitions()->button(0).durationMs, TransitionSpec::MaxDurationMs);
        QVERIFY(!runWithValue(QStringLiteral("SetTransitionDuration1"), QStringLiteral("rápido")).ok);
        QVERIFY(runWithValue(QStringLiteral("SetTransitionEffect4"), QStringLiteral("Cut")).ok);
        QVERIFY(!runWithValue(QStringLiteral("SetTransitionDuration4"), QStringLiteral("900")).ok);
        QCOMPARE(transitions()->button(3).durationMs, 0);
    }

    void transitionFunctionsNeedTheInputsPermission()
    {
        QVERIFY(run(QStringLiteral("SetTransitionEffect1"), {{QStringLiteral("value"), QStringLiteral("Wipe")}},
                    ApiPermission::Read)
                    .isForbidden());
        QVERIFY(run(QStringLiteral("Transition1"), {}, ApiPermission::Read).isForbidden());
        QCOMPARE(transitions()->button(0).kind, TransitionKind::Fade);
        QVERIFY(engine()->startedTransitions.isEmpty());
    }

    void withoutTheControllerThereAreNoButtonFunctions()
    {
        ApiTargets bare = rig->targets();
        bare.transitions = nullptr;
        ApiFunctions functions(bare);
        QVERIFY(!functions.permissionOf(QStringLiteral("Transition1")));
        QVERIFY(functions.permissionOf(QStringLiteral("Transition")));
        ApiState state(bare);
        QVERIFY(!state.state().contains(QStringLiteral("transitions")));
    }

    void stateAndEventListTheButtons()
    {
        const QJsonArray list = rig->api.state->state().value(QStringLiteral("transitions")).toArray();
        QCOMPARE(list.size(), TransitionButtonCount);
        QCOMPARE(list.at(2).toObject(), (QJsonObject{{QStringLiteral("number"), 3},
                                                     {QStringLiteral("name"), QStringLiteral("Wipe")},
                                                     {QStringLiteral("kind"), QStringLiteral("Wipe")},
                                                     {QStringLiteral("durationMs"), 800}}));
        QSignalSpy events(rig->api.state, &ApiState::eventOccurred);
        transitions()->setDuration(2, 900);
        transitions()->setDuration(2, 900); // sem mudança, sem evento
        QCOMPARE(events.size(), 1);
        QCOMPARE(events.first().at(0).toString(), QStringLiteral("transitions"));
        const QJsonArray sent = events.first().at(1).toJsonObject().value(QStringLiteral("transitions")).toArray();
        QCOMPARE(sent.at(2).toObject().value(QStringLiteral("durationMs")).toInt(), 900);
        QVERIFY(ApiState::eventNames().contains(QStringLiteral("transitions")));
    }

    // ---- obs-websocket ----

    void sceneTransitionListFollowsTheButtons()
    {
        const ObsWsResult result = obs(QStringLiteral("GetSceneTransitionList"));
        QVERIFY(result.ok());
        QCOMPARE(result.data.value(QStringLiteral("currentSceneTransitionName")).toString(), QStringLiteral("Fade"));
        QCOMPARE(result.data.value(QStringLiteral("currentSceneTransitionUuid")).toString(), transitionUuid(QStringLiteral("Fade")));
        QCOMPARE(result.data.value(QStringLiteral("currentSceneTransitionKind")).toString(), QStringLiteral("fade_transition"));
        const QJsonArray list = result.data.value(QStringLiteral("transitions")).toArray();
        QCOMPARE(list.size(), TransitionButtonCount);
        const QJsonObject stingerItem = list.at(3).toObject();
        QCOMPARE(stingerItem.value(QStringLiteral("transitionName")).toString(), QStringLiteral("Stinger"));
        QCOMPARE(stingerItem.value(QStringLiteral("transitionKind")).toString(), QStringLiteral("obs_stinger_transition"));
        QVERIFY(stingerItem.value(QStringLiteral("transitionFixed")).toBool());
        QVERIFY(stingerItem.value(QStringLiteral("transitionConfigurable")).toBool());
        QVERIFY(!list.at(0).toObject().value(QStringLiteral("transitionFixed")).toBool());
        QVERIFY(obs(QStringLiteral("GetTransitionKindList")).data.value(QStringLiteral("transitionKinds")).toArray()
                    .contains(QStringLiteral("wipe_transition")));
    }

    void currentSceneTransitionIsTheFirstButton()
    {
        transitions()->setWipeDirection(0, QStringLiteral("up"));
        ObsWsResult fade = obs(QStringLiteral("GetCurrentSceneTransition"));
        QCOMPARE(fade.data.value(QStringLiteral("transitionDuration")).toInt(), 500);
        QVERIFY(fade.data.value(QStringLiteral("transitionSettings")).isNull());
        transitions()->setKind(0, QStringLiteral("Wipe"));
        const ObsWsResult wipe = obs(QStringLiteral("GetCurrentSceneTransition"));
        QCOMPARE(wipe.data.value(QStringLiteral("transitionName")).toString(), QStringLiteral("Wipe 1"));
        QCOMPARE(wipe.data.value(QStringLiteral("transitionSettings")).toObject().value(QStringLiteral("wipeDirection")).toString(),
                 QStringLiteral("up"));
        transitions()->setButton(0, stinger(700));
        QVERIFY(obs(QStringLiteral("GetCurrentSceneTransition")).data.value(QStringLiteral("transitionDuration")).isNull());
    }

    void setCurrentSceneTransitionSwapsItIntoTheFirstButton()
    {
        QSignalSpy changed(transitions(), &TransitionsController::changed);
        QVERIFY(obs(QStringLiteral("SetCurrentSceneTransition"), {{QStringLiteral("transitionName"), QStringLiteral("Wipe")}}).ok());
        QCOMPARE(transitions()->names(), (QStringList{QStringLiteral("Wipe"), QStringLiteral("Merge"), QStringLiteral("Fade"),
                                                      QStringLiteral("Stinger")}));
        QCOMPARE(changed.size(), 1);
        // O Quick Play (TriggerStudioModeTransition) passa a usar o Wipe.
        QVERIFY(obs(QStringLiteral("TriggerStudioModeTransition")).ok());
        QCOMPARE(engine()->startedTransitions.constLast().kind, TransitionKind::Wipe);
        // Pelo uuid, e a atual de novo: nada muda.
        QVERIFY(obs(QStringLiteral("SetCurrentSceneTransition"), {{QStringLiteral("transitionUuid"), transitionUuid(QStringLiteral("Wipe"))}}).ok());
        QCOMPARE(changed.size(), 1);
        QCOMPARE(obs(QStringLiteral("SetCurrentSceneTransition"), {{QStringLiteral("transitionName"), QStringLiteral("Zoom")}}).code,
                 Status::ResourceNotFound);
        QCOMPARE(obs(QStringLiteral("SetCurrentSceneTransition")).code, Status::MissingRequestData);
    }

    void setCurrentSceneTransitionDuration()
    {
        const auto duration = [](double ms) { return QJsonObject{{QStringLiteral("transitionDuration"), ms}}; };
        QVERIFY(obs(QStringLiteral("SetCurrentSceneTransitionDuration"), duration(750)).ok());
        QCOMPARE(transitions()->button(0).durationMs, 750);
        QVERIFY(obs(QStringLiteral("SetCurrentSceneTransitionDuration"), duration(50)).ok()); // faixa do OBS, limite do 4clip
        QCOMPARE(transitions()->button(0).durationMs, TransitionSpec::MinDurationMs);
        QCOMPARE(obs(QStringLiteral("SetCurrentSceneTransitionDuration"), duration(20001)).code, Status::RequestFieldOutOfRange);
        transitions()->setKind(0, QStringLiteral("Cut"));
        QCOMPARE(obs(QStringLiteral("SetCurrentSceneTransitionDuration"), duration(750)).code, Status::InvalidResourceState);
    }

    void transitionEventsOnlyForTheCurrentOne()
    {
        ObsWsEvents events(rig->api.state, rig->targets(), nullptr);
        QSignalSpy occurred(&events, &ObsWsEvents::occurred);
        transitions()->setDuration(2, 900); // outro botão: nada no OBS
        QCOMPARE(occurred.size(), 0);
        transitions()->setDuration(0, 650);
        QCOMPARE(occurred.size(), 1);
        QCOMPARE(occurred.at(0).at(0).toInt(), ObsWs::EventSubscription::Transitions);
        QCOMPARE(occurred.at(0).at(1).toString(), QStringLiteral("CurrentSceneTransitionDurationChanged"));
        QCOMPARE(occurred.at(0).at(2).toJsonObject().value(QStringLiteral("transitionDuration")).toInt(), 650);
        transitions()->swapButtons(0, 3); // o Stinger vira o atual (duração fixa: só o nome)
        QCOMPARE(occurred.size(), 2);
        QCOMPARE(occurred.at(1).at(1).toString(), QStringLiteral("CurrentSceneTransitionChanged"));
        QCOMPARE(occurred.at(1).at(2).toJsonObject().value(QStringLiteral("transitionName")).toString(), QStringLiteral("Stinger"));
    }
};

QTEST_GUILESS_MAIN(TestApiTransitions)
#include "tst_apitransitions.moc"
