#include "ScoreboardMessage.h"
#include "TeamColors.h"

#include <QJsonArray>
#include <QTest>

using namespace fourclip::placar;

namespace {

ScoreboardView view()
{
    ScoreboardView value;
    value.periodLabel = QStringLiteral("2º tempo");
    value.periodShort = QStringLiteral("2T");
    value.teams = {TeamView {QStringLiteral("Mocidade Sede"), QStringLiteral("SED"),
                             TeamColors::colorOf(QStringLiteral("red")), TeamScore {2, 0, 4}},
                   TeamView {QStringLiteral("Mocidade Vila Nova"), QStringLiteral("VNV"),
                             TeamColors::colorOf(QStringLiteral("blue")), TeamScore {1, 0, 3}}};
    value.clockMs = 4032000;
    value.clockAtMs = 1764531671000;
    value.clockVisible = true;
    value.running = true;
    value.direction = ClockDirection::Up;
    value.added = 3;
    value.showsShootout = true;
    return value;
}

} // namespace

// Mensagem para a página scoreboard.html: o relógio corre na página a partir de clock.ms.
class TestScoreboardMessage : public QObject
{
    Q_OBJECT

private slots:
    void carriesClockLabelsColorsAndLook()
    {
        const ScoreboardLook look {ScoreboardLook::Layout::Bar, ScoreboardLook::Corner::TopRight};
        const QJsonObject state = ScoreboardMessage::state(view(), look);
        QCOMPARE(state.value(QStringLiteral("type")).toString(), QStringLiteral("state"));
        QCOMPARE(state.value(QStringLiteral("layout")).toString(), QStringLiteral("bar"));
        QCOMPARE(state.value(QStringLiteral("corner")).toString(), QStringLiteral("topRight"));
        const QJsonObject clock = state.value(QStringLiteral("clock")).toObject();
        QCOMPARE(clock.value(QStringLiteral("ms")).toInteger(), 4032000);
        QCOMPARE(clock.value(QStringLiteral("at")).toInteger(), 1764531671000);
        QVERIFY(clock.value(QStringLiteral("running")).toBool());
        QVERIFY(clock.value(QStringLiteral("visible")).toBool());
        QCOMPARE(clock.value(QStringLiteral("direction")).toString(), QStringLiteral("up"));
        const QJsonObject period = state.value(QStringLiteral("period")).toObject();
        QCOMPARE(period.value(QStringLiteral("label")).toString(), QStringLiteral("2º tempo"));
        QCOMPARE(period.value(QStringLiteral("short")).toString(), QStringLiteral("2T"));
        QCOMPARE(state.value(QStringLiteral("added")).toInt(), 3);
        QVERIFY(state.value(QStringLiteral("showsShootout")).toBool());
        QVERIFY(!state.value(QStringLiteral("usesSets")).toBool());
    }

    void carriesBothTeams()
    {
        const QJsonObject state = ScoreboardMessage::state(view(), ScoreboardLook {});
        const QJsonObject home = state.value(QStringLiteral("home")).toObject();
        const QJsonObject away = state.value(QStringLiteral("away")).toObject();
        QCOMPARE(home.value(QStringLiteral("name")).toString(), QStringLiteral("Mocidade Sede"));
        QCOMPARE(home.value(QStringLiteral("short")).toString(), QStringLiteral("SED"));
        QCOMPARE(home.value(QStringLiteral("color")).toString(), QStringLiteral("#D92D20"));
        QCOMPARE(home.value(QStringLiteral("points")).toInt(), 2);
        QCOMPARE(home.value(QStringLiteral("shootout")).toInt(), 4);
        QCOMPARE(away.value(QStringLiteral("color")).toString(), QStringLiteral("#1D4ED8"));
        QCOMPARE(away.value(QStringLiteral("points")).toInt(), 1);
        QCOMPARE(state.value(QStringLiteral("layout")).toString(), QStringLiteral("bar"));
        QCOMPARE(state.value(QStringLiteral("corner")).toString(), QStringLiteral("topLeft"));
    }

    void carriesClosedSets()
    {
        ScoreboardView volleyball = view();
        volleyball.usesSets = true;
        volleyball.setScores = {{25, 20}, {18, 25}};
        const QJsonObject state = ScoreboardMessage::state(volleyball, ScoreboardLook {});
        const QJsonArray sets = state.value(QStringLiteral("sets")).toArray();
        QCOMPARE(sets.size(), 2);
        QCOMPARE(sets.at(1).toArray().at(0).toInt(), 18);
        QCOMPARE(sets.at(1).toArray().at(1).toInt(), 25);
    }
};

QTEST_GUILESS_MAIN(TestScoreboardMessage)
#include "tst_sb_message.moc"
