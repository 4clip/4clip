#include "HubFixture.h"

#include "ClockText.h"
#include "PlacarActions.h"
#include "PlacarTexts.h"
#include "RecoveryStore.h"

#include <QTest>

using namespace fourclip;
using namespace fourclip::placar;
using namespace fourclip::placar::test;

namespace {

constexpr qint64 Second = 1000;
constexpr qint64 StoppedMs = 3 * 60 * Second + 5 * Second; // "+3:05"
constexpr qint64 ThreeHours = 3LL * 60 * 60 * Second;

QString recoveryPath(const HubFixture &f)
{
    return f.recoveryPath();
}

// O mesmo jogo, mais adiantado: `homePoints` e a revisão `revision`.
QVariantMap advanced(QVariantMap game, int homePoints, qint64 revision)
{
    QVariantMap home = game.value(QStringLiteral("home")).toMap();
    home.insert(QStringLiteral("points"), homePoints);
    game.insert(QStringLiteral("home"), home);
    game.insert(QStringLiteral("revision"), revision);
    return game;
}

// Grava `game` no recovery.json e recria o hub, como o 4clip aberto de novo depois de uma queda
// (o arquivo é lido uma vez, quando o plugin ativa).
void restartWithRecovery(HubFixture &f, const QVariantMap &game, qint64 savedAt)
{
    RecoveryStore(recoveryPath(f)).save(game, savedAt);
    f.restart();
}

QString kindOf(const HubFixture &f)
{
    return f.hub->resumeNotice().value(QStringLiteral("kind")).toString();
}

} // namespace

// Retomada (docs/plugins/PLACAR.md, seção 6.3): o recovery.json acompanha cada mudança; ao abrir o
// preset, o placar mais novo deste computador é oferecido, o relógio sempre volta parado e, se
// ele corria, o operador escolhe continuar do tempo gravado ou somar o tempo parado.
class RecoveryTest : public QObject
{
    Q_OBJECT

private slots:
    void eachChangeGoesToTheRecoveryFile()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::HomePlus));
        const QVariantMap saved = RecoveryStore(recoveryPath(f)).find(f.hub->match().uid());
        QCOMPARE(saved.value(QStringLiteral("revision")).toLongLong(), qlonglong(2));
        QCOMPARE(saved.value(QStringLiteral("home")).toMap().value(QStringLiteral("points")).toInt(), 1);
        QVERIFY(f.run(Actions::AwayPlus));
        QCOMPARE(RecoveryStore(recoveryPath(f)).find(f.hub->match().uid()).value(QStringLiteral("revision")).toLongLong(),
                 qlonglong(3));
    }

    void newerGameOnThisComputerIsOffered()
    {
        HubFixture f;
        const QVariantMap preset = savedGame(1, 3);
        restartWithRecovery(f, advanced(preset, 4, 5), SampleWallMs);
        QSignalSpy noticed(f.hub.get(), &MatchHub::resumeNoticeChanged);
        f.addInput(1, {{QStringLiteral("game"), preset}});
        QCOMPARE(f.points(Side::Home), 1); // nada muda sem o operador
        QCOMPARE(kindOf(f), QStringLiteral("newer"));
        QCOMPARE(noticed.count(), 1);
        const QVariantMap notice = f.hub->resumeNotice();
        QCOMPARE(notice.value(QStringLiteral("text")).toString(),
                 QStringLiteral("Este jogo tem um placar mais novo salvo neste computador às %1: SED 4 × 0 VNV, 1º tempo.")
                     .arg(PlacarTexts::timeOfDay(SampleWallMs)));
        QCOMPARE(notice.value(QStringLiteral("primary")).toString(), QStringLiteral("Usar o mais novo"));
        QCOMPARE(notice.value(QStringLiteral("secondary")).toString(), QStringLiteral("Manter o do preset"));
    }

    void olderOrEqualRecoveryIsNotOffered()
    {
        HubFixture f;
        const QVariantMap preset = savedGame(1, 5);
        restartWithRecovery(f, advanced(preset, 0, 5), SampleWallMs);
        f.addInput(1, {{QStringLiteral("game"), preset}});
        QVERIFY(!f.hub->hasResumeNotice());
    }

    void usingTheNewerGameSavesItInEveryInput()
    {
        HubFixture f;
        const QVariantMap preset = savedGame(1, 3);
        restartWithRecovery(f, advanced(preset, 4, 5), SampleWallMs);
        f.host.addInput(1, {{QStringLiteral("game"), preset}});
        f.host.addInput(2, {{QStringLiteral("game"), preset}});
        f.hub->syncInputs();
        const int eventsBefore = int(f.host.events.size());
        QVERIFY(f.hub->resolveResume(MatchHub::ResumeChoice::Primary));
        QCOMPARE(f.points(Side::Home), 4);
        QCOMPARE(f.hub->match().revision(), qint64(6));
        QCOMPARE(f.gameOf(1).value(QStringLiteral("revision")).toLongLong(), qlonglong(6));
        QCOMPARE(f.gameOf(1), f.gameOf(2));
        QVERIFY(!f.hub->hasResumeNotice());
        QCOMPARE(int(f.host.events.size()), eventsBefore); // retomada não é scoreboard.changed
        QVERIFY(!f.hub->resolveResume(MatchHub::ResumeChoice::Primary)); // já respondido
    }

    void keepingThePresetGameChangesNothing()
    {
        HubFixture f;
        const QVariantMap preset = savedGame(1, 3);
        restartWithRecovery(f, advanced(preset, 4, 5), SampleWallMs);
        f.addInput(1, {{QStringLiteral("game"), preset}});
        QVERIFY(f.hub->resolveResume(MatchHub::ResumeChoice::Secondary));
        QCOMPARE(f.points(Side::Home), 1);
        QCOMPARE(f.hub->match().revision(), qint64(3));
        QVERIFY(!f.hub->hasResumeNotice());
    }

    // Antes o mais novo continuava no recovery.json e o aviso voltava a cada abertura do preset.
    void keepingThePresetGameIsRemembered()
    {
        HubFixture f;
        const QVariantMap preset = savedGame(1, 3);
        restartWithRecovery(f, advanced(preset, 4, 5), SampleWallMs);
        f.addInput(1, {{QStringLiteral("game"), preset}});
        QVERIFY(f.hub->resolveResume(MatchHub::ResumeChoice::Secondary));
        f.restart(); // o 4clip aberto de novo, sem mexer no placar
        f.hub->syncInputs();
        QVERIFY(!f.hub->hasResumeNotice());
        QCOMPARE(f.points(Side::Home), 1);
    }

    void runningClockComesBackPausedWithTheQuestion()
    {
        HubFixture f;
        f.wall = SampleWallMs + StoppedMs;
        f.addInput(1, {{QStringLiteral("game"), savedGame(0, 7, true)}});
        QVERIFY(!f.hub->match().clock().running());
        QCOMPARE(f.hub->match().clockDisplayMs(f.now), qint64(60 * Second));
        QCOMPARE(kindOf(f), QStringLiteral("running"));
        const QVariantMap notice = f.hub->resumeNotice();
        QCOMPARE(notice.value(QStringLiteral("text")).toString(),
                 QStringLiteral("O relógio estava correndo quando o placar foi salvo, às %1. Ele voltou parado.")
                     .arg(PlacarTexts::timeOfDay(SampleWallMs)));
        QCOMPARE(notice.value(QStringLiteral("primary")).toString(), QStringLiteral("Continuar de 1:00"));
        QCOMPARE(notice.value(QStringLiteral("secondary")).toString(), QStringLiteral("Somar o tempo parado (+3:05)"));
        QCOMPARE(f.host.statuses.value(1), QStringLiteral("SED 0 × 0 VNV · 1º tempo · relógio parado"));
    }

    void continuingKeepsTheSavedTimePaused()
    {
        HubFixture f;
        f.wall = SampleWallMs + StoppedMs;
        f.addInput(1, {{QStringLiteral("game"), savedGame(0, 7, true)}});
        QVERIFY(f.hub->resolveResume(MatchHub::ResumeChoice::Primary));
        QVERIFY(!f.hub->hasResumeNotice());
        QVERIFY(!f.hub->match().clock().running()); // nunca corre sozinho
        QCOMPARE(f.hub->match().clockDisplayMs(f.now), qint64(60 * Second));
        QCOMPARE(f.hub->match().revision(), qint64(7));
    }

    void addingTheStoppedTimeMovesTheClockAndCanBeUndone()
    {
        HubFixture f;
        f.wall = SampleWallMs + StoppedMs;
        f.addInput(1, {{QStringLiteral("game"), savedGame(0, 7, true)}});
        QVERIFY(f.hub->resolveResume(MatchHub::ResumeChoice::Secondary));
        QVERIFY(!f.hub->hasResumeNotice());
        QVERIFY(!f.hub->match().clock().running());
        QCOMPARE(ClockText::of(f.hub->match().clockDisplayMs(f.now)), QStringLiteral("4:05"));
        QVERIFY(f.run(Actions::Undo));
        QCOMPARE(ClockText::of(f.hub->match().clockDisplayMs(f.now)), QStringLiteral("1:00"));
    }

    void countdownSubtractsTheStoppedTime()
    {
        HubFixture f;
        Match futsal(SportRules::defaultsFor(Sport::Futsal));
        futsal.setRevision(2);
        QVERIFY(futsal.startClock(0));
        const QVariantMap saved = futsal.toMap(60 * Second, SampleWallMs); // 19:00 restantes
        f.wall = SampleWallMs + StoppedMs;
        f.addInput(1, {{QStringLiteral("game"), saved}});
        QCOMPARE(kindOf(f), QStringLiteral("running"));
        // Antes o botão dizia "Somar (+3:05)" e o relógio regressivo descia.
        QCOMPARE(f.hub->resumeNotice().value(QStringLiteral("secondary")).toString(),
                 QStringLiteral("Descontar o tempo parado (−3:05)"));
        QVERIFY(f.hub->resolveResume(MatchHub::ResumeChoice::Secondary));
        QCOMPARE(ClockText::of(f.hub->match().clockDisplayMs(f.now)), QStringLiteral("15:55"));
    }

    void savedMoreThanThreeHoursAgoAsksNothing()
    {
        HubFixture f;
        f.wall = SampleWallMs + ThreeHours;
        f.addInput(1, {{QStringLiteral("game"), savedGame(0, 7, true)}});
        QVERIFY(!f.hub->hasResumeNotice());
        QVERIFY(!f.hub->match().clock().running());
    }

    void pausedClockAsksNothing()
    {
        HubFixture f;
        f.wall = SampleWallMs + StoppedMs;
        f.addInput(1, {{QStringLiteral("game"), savedGame(0, 7, false)}});
        QVERIFY(!f.hub->hasResumeNotice());
        QVERIFY(!f.hub->resolveResume(MatchHub::ResumeChoice::Primary));
    }

    void newerThenRunningAsksAboutTheClockOfTheNewerGame()
    {
        HubFixture f;
        Match game(SportRules::defaultsFor(Sport::Football));
        game.setRevision(3);
        const QVariantMap preset = game.toMap(0, SampleWallMs);
        QVERIFY(game.startClock(0));
        game.setRevision(9);
        const QVariantMap newer = game.toMap(2 * 60 * Second, SampleWallMs);
        restartWithRecovery(f, newer, SampleWallMs);
        f.wall = SampleWallMs + StoppedMs;
        f.addInput(1, {{QStringLiteral("game"), preset}});
        QCOMPARE(kindOf(f), QStringLiteral("newer"));
        QVERIFY(f.hub->resolveResume(MatchHub::ResumeChoice::Primary));
        QCOMPARE(kindOf(f), QStringLiteral("running"));
        QCOMPARE(f.hub->resumeNotice().value(QStringLiteral("primary")).toString(), QStringLiteral("Continuar de 2:00"));
        QVERIFY(!f.hub->match().clock().running());
    }

    void touchingTheGameDismissesTheNotice()
    {
        HubFixture f;
        f.wall = SampleWallMs + StoppedMs;
        f.addInput(1, {{QStringLiteral("game"), savedGame(0, 7, true)}});
        QVERIFY(f.hub->hasResumeNotice());
        QSignalSpy noticed(f.hub.get(), &MatchHub::resumeNoticeChanged);
        QVERIFY(f.run(Actions::HomePlus));
        QVERIFY(!f.hub->hasResumeNotice());
        QCOMPARE(noticed.count(), 1);
    }

    void leavingThePresetDropsTheNotice()
    {
        HubFixture f;
        f.wall = SampleWallMs + StoppedMs;
        f.addInput(1, {{QStringLiteral("game"), savedGame(0, 7, true)}});
        f.removeInput(1);
        QVERIFY(!f.hub->hasResumeNotice());
    }

    void keepsAtMostTenGames()
    {
        HubFixture f;
        RecoveryStore store(recoveryPath(f));
        QString first;
        for (int i = 0; i < RecoveryStore::MaxGames + 1; ++i) {
            const QVariantMap game = Match().toMap(0, SampleWallMs);
            if (i == 0)
                first = game.value(QStringLiteral("uid")).toString();
            QVERIFY(store.save(game, SampleWallMs + i));
        }
        QCOMPARE(store.size(), RecoveryStore::MaxGames);
        QVERIFY(store.find(first).isEmpty()); // o gravado há mais tempo saiu
        QCOMPARE(RecoveryStore(recoveryPath(f)).size(), RecoveryStore::MaxGames); // e no arquivo também
        QVERIFY(!store.save({}, SampleWallMs)); // sem uid
    }
};

QTEST_MAIN(RecoveryTest)
#include "tst_sb_recovery.moc"
