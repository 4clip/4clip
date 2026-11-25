#include "HubFixture.h"

#include "MatchCommands.h"
#include "PlacarActions.h"

#include <QTest>

using namespace fourclip;
using namespace fourclip::placar;
using namespace fourclip::placar::test;

namespace {

QVariantMap value(const QString &text)
{
    return {{Actions::ValueParam, text}};
}

} // namespace

// Cada ação do Placar (tabela 5.2 do desenho) no jogo do preset, e os parâmetros das ações que só
// a API manda. Ação que não muda nada devolve false.
class CommandsTest : public QObject
{
    Q_OBJECT

private slots:
    void pointActionsAddAndRemove()
    {
        HubFixture f;
        f.addInput(1, draftState(QStringLiteral("basketball")));
        QVERIFY(f.run(Actions::HomePlus));
        QVERIFY(f.run(Actions::HomePlus2));
        QVERIFY(f.run(Actions::HomePlus3));
        QCOMPARE(f.points(Side::Home), 6);
        QVERIFY(f.run(Actions::AwayPlus));
        QVERIFY(f.run(Actions::AwayPlus2));
        QVERIFY(f.run(Actions::AwayPlus3));
        QVERIFY(f.run(Actions::AwayMinus));
        QCOMPARE(f.points(Side::Away), 5);
        QVERIFY(f.run(Actions::HomeMinus));
        QCOMPARE(f.points(Side::Home), 5);
    }

    void pointsNeverGoNegative()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(!f.run(Actions::HomeMinus));
        QCOMPARE(f.points(Side::Home), 0);
    }

    void clockActions()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::ClockStart));
        QVERIFY(!f.run(Actions::ClockStart)); // já corre
        QVERIFY(f.hub->match().clock().running());
        QVERIFY(f.run(Actions::ClockPause));
        QVERIFY(!f.run(Actions::ClockPause));
        QVERIFY(f.run(Actions::ClockToggle));
        QVERIFY(f.hub->match().clock().running());
        QVERIFY(f.run(Actions::ClockToggle));
        QVERIFY(!f.hub->match().clock().running());
    }

    void periodActions()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(!f.run(Actions::PreviousPeriod)); // já no primeiro
        QVERIFY(f.run(Actions::NextPeriod));
        QCOMPARE(f.hub->match().period().kind, PeriodKind::Break);
        QVERIFY(f.run(Actions::PreviousPeriod));
        QCOMPARE(f.hub->match().periodIndex(), 0);
    }

    void addedTimeActions()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::AddedPlus));
        QVERIFY(f.run(Actions::AddedPlus));
        QVERIFY(f.run(Actions::AddedMinus));
        QCOMPARE(f.hub->match().addedMinutes(), 1);

        HubFixture futsal; // regressivo: sem acréscimos
        futsal.addInput(1, draftState(QStringLiteral("futsal")));
        QVERIFY(!futsal.run(Actions::AddedPlus));
    }

    void undoAndReset()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(!f.run(Actions::Undo)); // nada a desfazer
        QVERIFY(f.run(Actions::HomePlus));
        QVERIFY(f.run(Actions::AwayPlus));
        QVERIFY(f.run(Actions::Undo));
        QCOMPARE(f.points(Side::Away), 0);
        QCOMPARE(f.points(Side::Home), 1);
        QVERIFY(f.run(Actions::NextPeriod));
        QVERIFY(f.run(Actions::Reset)); // atalho: sem confirmação
        QCOMPARE(f.points(Side::Home), 0);
        QCOMPARE(f.hub->match().periodIndex(), 0);
        QCOMPARE(f.hub->match().team(Side::Home).shortName, QStringLiteral("SED")); // os times ficam
        QVERIFY(f.run(Actions::Undo)); // o Desfazer volta tudo
        QCOMPARE(f.points(Side::Home), 1);
        QCOMPARE(f.hub->match().periodIndex(), 1);
    }

    void unknownActionDoesNothing()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(!f.run(QStringLiteral("placar.nada")));
        QVERIFY(!MatchCommands::isSimple(QStringLiteral("placar.nada")));
        QVERIFY(MatchCommands::isSimple(Actions::Reset));
    }

    void setScoreParameters()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::SetScore, {{Actions::TeamParam, QStringLiteral("away")}, {Actions::ValueParam, QStringLiteral("3")}}));
        QCOMPARE(f.points(Side::Away), 3);
        QVERIFY(!f.run(Actions::SetScore, {{Actions::TeamParam, QStringLiteral("visitante")}, {Actions::ValueParam, QStringLiteral("1")}}));
        QVERIFY(!f.run(Actions::SetScore, {{Actions::TeamParam, QStringLiteral("home")}, {Actions::ValueParam, QStringLiteral("-1")}}));
        QVERIFY(!f.run(Actions::SetScore, {{Actions::TeamParam, QStringLiteral("home")}, {Actions::ValueParam, QStringLiteral("dois")}}));
        QVERIFY(!f.run(Actions::SetScore, {{Actions::TeamParam, QStringLiteral("away")}, {Actions::ValueParam, QStringLiteral("3")}})); // igual
        // Acima do que o preset guarda: antes era aceito e voltava 0 ao reabrir.
        QVERIFY(!f.run(Actions::SetScore, {{Actions::TeamParam, QStringLiteral("home")}, {Actions::ValueParam, QStringLiteral("10000")}}));
        QVERIFY(f.run(Actions::SetScore, {{Actions::TeamParam, QStringLiteral("home")}, {Actions::ValueParam, QStringLiteral("9999")}}));
        QVERIFY(!f.run(Actions::HomePlus));
        QCOMPARE(f.points(Side::Home), 9999);
    }

    void setClockParameters()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::SetClock, value(QStringLiteral("32:10"))));
        QCOMPARE(f.hub->match().clockDisplayMs(f.now), qint64((32 * 60 + 10) * 1000));
        QVERIFY(f.run(Actions::SetClock, value(QStringLiteral("1930"))));
        QCOMPARE(f.hub->match().clockDisplayMs(f.now), qint64(1930 * 1000));
        QVERIFY(!f.run(Actions::SetClock, value(QStringLiteral("abc"))));
        QVERIFY(!f.run(Actions::SetClock, value(QStringLiteral("10:75"))));
        QVERIFY(f.run(Actions::NextPeriod));
        QVERIFY(f.run(Actions::NextPeriod)); // 2º tempo, que começa em 45:00
        QVERIFY(!f.run(Actions::SetClock, value(QStringLiteral("40:00"))));
        QCOMPARE(f.hub->match().clockDisplayMs(f.now), qint64(45 * 60 * 1000));
    }

    void setPeriodCountsFromOne()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::SetPeriod, value(QStringLiteral("3"))));
        QCOMPARE(f.hub->match().periodIndex(), 2); // 2º tempo
        QVERIFY(f.run(Actions::SetPeriod, value(QStringLiteral("6"))));
        QCOMPARE(f.hub->match().period().kind, PeriodKind::Shootout); // extras entram por aqui
        QVERIFY(!f.run(Actions::SetPeriod, value(QStringLiteral("0"))));
        QVERIFY(!f.run(Actions::SetPeriod, value(QStringLiteral("99"))));
    }

    void setAddedParameters()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::SetAdded, value(QStringLiteral("3"))));
        QCOMPARE(f.hub->match().addedMinutes(), 3);
        QVERIFY(!f.run(Actions::SetAdded, value(QStringLiteral("31"))));
        QVERIFY(!f.run(Actions::SetAdded, value(QStringLiteral("x"))));
    }

    void extraParametersOnASimpleActionAreIgnored()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::HomePlus, value(QStringLiteral("9"))));
        QCOMPARE(f.points(Side::Home), 1);
        QVERIFY(MatchCommands::needsParameters(Actions::SetScore));
        QVERIFY(!MatchCommands::needsParameters(Actions::HomePlus));
    }

    // Uma tabela só: cada ação tem rótulo, ícone e operação; as de API declaram os parâmetros.
    void everyCommandIsDescribedOnce()
    {
        QStringList ids;
        for (const MatchCommands::Command &command : MatchCommands::all()) {
            QVERIFY2(!ids.contains(command.id), qPrintable(command.id));
            ids.append(command.id);
            QVERIFY(command.label && *command.label);
            QVERIFY(command.icon && *command.icon);
            QCOMPARE(MatchCommands::needsParameters(command.id), !command.parameters.isEmpty());
            QVERIFY(command.parameters.isEmpty() ? bool(command.run) : bool(command.runWith));
        }
        QCOMPARE(ids.size(), 21);
        QVERIFY(!ids.contains(Actions::OpenWindow)); // não mexe no jogo: é do plugin
    }
};

QTEST_MAIN(CommandsTest)
#include "tst_sb_commands.moc"
