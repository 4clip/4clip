#include "HubFixture.h"

#include "PlacarActions.h"
#include "ScoreboardController.h"
#include "ScoreboardEvents.h"

#include <QTest>

using namespace fourclip;
using namespace fourclip::placar;
using namespace fourclip::placar::test;

namespace {

QList<QVariantMap> eventsOf(const plugincommon::test::FakeHost &host)
{
    QList<QVariantMap> found;
    for (const auto &event : host.events) {
        if (event.first == ScoreboardEvents::Changed)
            found.append(event.second);
    }
    return found;
}

QString lastChange(const plugincommon::test::FakeHost &host)
{
    return eventsOf(host).value(eventsOf(host).size() - 1).value(QStringLiteral("change")).toString();
}

} // namespace

// scoreboard.changed (webhooks e API): sai em pontos, período, times, zerar e desfazer; nunca no
// tique, ao iniciar/pausar ou ajustar o relógio, nos acréscimos nem ao abrir o preset.
class EventsTest : public QObject
{
    Q_OBJECT

private slots:
    void declarationHasTheContractFields()
    {
        const plugin::Event event = ScoreboardEvents::declaration();
        QCOMPARE(event.name, QStringLiteral("scoreboard.changed"));
        QCOMPARE(event.group, QStringLiteral("input"));
        QCOMPARE(event.label, QStringLiteral("Placar mudou"));
        for (const char *key : {"home", "away", "homePoints", "awayPoints", "period", "change"})
            QVERIFY(event.example.contains(QLatin1String(key)));
    }

    void pointsPublishWithTheScore()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(eventsOf(f.host).isEmpty()); // criar o input não é mudança
        QVERIFY(f.run(Actions::HomePlus));
        QCOMPARE(eventsOf(f.host).size(), 1);
        const QVariantMap data = eventsOf(f.host).constFirst();
        QCOMPARE(data.value(QStringLiteral("home")).toString(), QStringLiteral("SED"));
        QCOMPARE(data.value(QStringLiteral("away")).toString(), QStringLiteral("VNV"));
        QCOMPARE(data.value(QStringLiteral("homePoints")).toInt(), 1);
        QCOMPARE(data.value(QStringLiteral("awayPoints")).toInt(), 0);
        QCOMPARE(data.value(QStringLiteral("period")).toString(), QStringLiteral("1º tempo"));
        QCOMPARE(data.value(QStringLiteral("change")).toString(), QStringLiteral("points"));
    }

    void periodResetUndoAndTeamsPublish()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::NextPeriod));
        QCOMPARE(lastChange(f.host), QStringLiteral("period"));
        QVERIFY(f.run(Actions::Reset));
        QCOMPARE(lastChange(f.host), QStringLiteral("reset"));
        QVERIFY(f.run(Actions::Undo));
        QCOMPARE(lastChange(f.host), QStringLiteral("undo"));
        ScoreboardController controller(f.hub.get(), nullptr);
        QVERIFY(controller.setTeam(QStringLiteral("home"), QStringLiteral("Sede"), QStringLiteral("sde"), {}));
        QCOMPARE(lastChange(f.host), QStringLiteral("teams"));
        QCOMPARE(f.hub->match().team(Side::Home).shortName, QStringLiteral("SDE"));
        QCOMPARE(eventsOf(f.host).size(), 4);
    }

    void clockAddedTimeAndTicksDoNotPublish()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::ClockToggle));
        f.now += 2000;
        f.hub->tick();
        QVERIFY(f.run(Actions::ClockPause));
        QVERIFY(f.run(Actions::SetClock, {{Actions::ValueParam, QStringLiteral("10:00")}}));
        QVERIFY(f.run(Actions::AddedPlus));
        QVERIFY(eventsOf(f.host).isEmpty());
    }

    void openingAPresetDoesNotPublish()
    {
        HubFixture f;
        f.host.addInput(1, {{QStringLiteral("game"), savedGame(2, 9)}});
        f.hub->syncInputs();
        f.addInput(2);
        QVERIFY(eventsOf(f.host).isEmpty());
    }
};

QTEST_MAIN(EventsTest)
#include "tst_sb_events.moc"
