#include "FakeEngine.h"
#include "InputKind.h"
#include "InputModel.h"
#include "Playlist.h"
#include "PlaylistController.h"
#include "PlaylistModel.h"
#include "SwitcherController.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Playlist do rodapé: edição (adicionar, tempo, mover, remover), tocar sozinha, transição,
// espera pela transição do operador e inputs apagados.
class TestPlaylistController : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    PlaylistController *playlist = nullptr;

    static Input input(InputId id)
    {
        Input result;
        result.id = id;
        result.name = QStringLiteral("Input %1").arg(id);
        return result;
    }

    // Itens com os inputs pedidos, nessa ordem, 10 s cada.
    void fill(const QList<InputId> &ids)
    {
        for (InputId id : ids)
            playlist->addInput(id);
    }

    QVariant role(int row, int role) const { return playlist->items()->data(playlist->items()->index(row), role); }
    TransitionKind lastKind() const { return engine->startedTransitions.last().kind; }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        QList<Input> list;
        for (int id = 1; id <= 5; ++id)
            list.append(input(id));
        inputs->setInputs(list);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        playlist = new PlaylistController(inputs, switcher, this);
        switcher->reset(NoInput, NoInput);
    }

    void cleanup()
    {
        delete playlist;
        delete switcher;
        delete inputs;
        delete engine;
    }

    // --- Domínio ------------------------------------------------------------------------

    void nextIndexLoopsOrEnds()
    {
        Playlist value;
        value.entries = {{1, 1000}, {2, 1000}, {3, 1000}};
        QCOMPARE(value.nextIndex(-1), 0);
        QCOMPARE(value.nextIndex(0), 1);
        QCOMPARE(value.nextIndex(2), 0);
        value.loop = false;
        QCOMPARE(value.nextIndex(2), -1);
        QCOMPARE(Playlist().nextIndex(-1), -1);
    }

    void parsesDurations()
    {
        QCOMPARE(Playlist::parseDurationMs(QStringLiteral("10")), 10000);
        QCOMPARE(Playlist::parseDurationMs(QStringLiteral(" 1:30 ")), 90000);
        QCOMPARE(Playlist::parseDurationMs(QStringLiteral("0")), Playlist::MinDurationMs);
        QCOMPARE(Playlist::parseDurationMs(QStringLiteral("99999")), Playlist::MaxDurationMs);
        QCOMPARE(Playlist::parseDurationMs(QStringLiteral("abc")), -1);
        QCOMPARE(Playlist::parseDurationMs(QStringLiteral("-5")), -1);
        QCOMPARE(Playlist::parseDurationMs(QString()), -1);
    }

    void mapRoundTripAndUntrustedFile()
    {
        Playlist value;
        value.entries = {{2, 5000}, {4, 12000}};
        value.transition = QStringLiteral("Merge");
        value.loop = false;
        QCOMPARE(Playlist::fromMap(value.toMap()), value);

        const QVariantMap bad{{QStringLiteral("entries"),
                               QVariantList{QVariantMap{{QStringLiteral("input"), 1}, {QStringLiteral("durationMs"), 5}}}}};
        const Playlist read = Playlist::fromMap(bad);
        QCOMPARE(read.entries.value(0).durationMs, Playlist::MinDurationMs);
        QVERIFY(read.loop); // sem a chave: repetir, o padrão
        QCOMPARE(Playlist::fromMap({}), Playlist());
    }

    void indexFollowsMoves()
    {
        QCOMPARE(Playlist::indexAfterMove(1, 1, 3), 3);
        QCOMPARE(Playlist::indexAfterMove(2, 0, 3), 1);
        QCOMPARE(Playlist::indexAfterMove(2, 4, 0), 3);
        QCOMPARE(Playlist::indexAfterMove(2, 3, 4), 2);
        QCOMPARE(Playlist::indexAfterMove(-1, 0, 2), -1);
    }

    // --- Edição -------------------------------------------------------------------------

    void addInputAppendsWithDefaultTime()
    {
        QSignalSpy changed(playlist, &PlaylistController::changed);
        playlist->addInput(3);
        QCOMPARE(playlist->count(), 1);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(role(0, PlaylistModel::InputIdRole).toInt(), 3);
        QCOMPARE(role(0, PlaylistModel::NameRole).toString(), QStringLiteral("Input 3"));
        QCOMPARE(role(0, PlaylistModel::NumberRole).toInt(), 3);
        QCOMPARE(role(0, PlaylistModel::DurationRole).toString(), QStringLiteral("0:10"));
    }

    void addUnknownInputIsIgnored()
    {
        QSignalSpy changed(playlist, &PlaylistController::changed);
        playlist->addInput(99);
        playlist->addInput(NoInput);
        QCOMPARE(playlist->count(), 0);
        QCOMPARE(changed.count(), 0);
    }

    void setDurationAcceptsSecondsAndMinutes()
    {
        fill({1});
        QSignalSpy data(playlist->items(), &QAbstractItemModel::dataChanged);
        QVERIFY(playlist->setDuration(0, QStringLiteral("1:30")));
        QCOMPARE(role(0, PlaylistModel::DurationRole).toString(), QStringLiteral("1:30"));
        QCOMPARE(data.count(), 1);
        QCOMPARE(data.first().at(2).value<QList<int>>(), (QList<int>{PlaylistModel::DurationRole, PlaylistModel::AutoRole, PlaylistModel::DurationMsRole}));
        QVERIFY(!playlist->setDuration(0, QStringLiteral("muito")));
        QVERIFY(!playlist->setDuration(5, QStringLiteral("10")));
        QCOMPARE(playlist->playlist().entries.first().durationMs, 90000);
    }

    void moveAndRemove()
    {
        fill({1, 2, 3});
        playlist->move(0, 2);
        QCOMPARE(role(2, PlaylistModel::InputIdRole).toInt(), 1);
        playlist->move(0, 7); // fora da lista: ignorado
        playlist->remove(1);
        QCOMPARE(playlist->count(), 2);
        QCOMPARE(role(0, PlaylistModel::InputIdRole).toInt(), 2);
        QCOMPARE(role(1, PlaylistModel::InputIdRole).toInt(), 1);
        playlist->remove(-1);
        QCOMPARE(playlist->count(), 2);
    }

    void deletedInputLeavesThePlaylist()
    {
        fill({1, 2, 1});
        inputs->remove(1);
        QCOMPARE(playlist->count(), 1);
        QCOMPARE(role(0, PlaylistModel::InputIdRole).toInt(), 2);
    }

    void renamedInputUpdatesTheRow()
    {
        fill({2});
        Input renamed = *inputs->find(2);
        renamed.name = QStringLiteral("Púlpito");
        inputs->replace(renamed);
        QCOMPARE(role(0, PlaylistModel::NameRole).toString(), QStringLiteral("Púlpito"));
    }

    // --- Tocar --------------------------------------------------------------------------

    void startAirsTheFirstItem()
    {
        fill({2, 3});
        QSignalSpy running(playlist, &PlaylistController::runningChanged);
        playlist->start();
        QVERIFY(playlist->running());
        QCOMPARE(running.count(), 1);
        QCOMPARE(playlist->currentIndex(), 0);
        QCOMPARE(switcher->incomingId(), 2);
        QCOMPARE(lastKind(), TransitionKind::Fade); // sem escolha: Quick Play (botão 1)
        engine->finish();
        QCOMPARE(switcher->programId(), 2);
        QVERIFY(role(0, PlaylistModel::CurrentRole).toBool());
        QCOMPARE(playlist->remainingText(), QStringLiteral("0:10"));
    }

    void startWithEmptyListDoesNothing()
    {
        playlist->start();
        QVERIFY(!playlist->running());
        QVERIFY(engine->startedTransitions.isEmpty());
    }

    void timeUpAirsTheNextItem()
    {
        fill({2, 3});
        playlist->setDuration(0, QStringLiteral("1"));
        playlist->start();
        engine->finish();
        QTRY_COMPARE_WITH_TIMEOUT(playlist->currentIndex(), 1, 3000);
        QCOMPARE(switcher->incomingId(), 3);
        engine->finish();
        QCOMPARE(switcher->programId(), 3);
        QVERIFY(!role(0, PlaylistModel::CurrentRole).toBool());
        QVERIFY(role(1, PlaylistModel::CurrentRole).toBool());
    }

    void lastItemLoopsBackToTheFirst()
    {
        fill({2, 3});
        playlist->start();
        engine->finish();
        playlist->next();
        engine->finish();
        playlist->next();
        QCOMPARE(playlist->currentIndex(), 0);
        QCOMPARE(switcher->incomingId(), 2);
        QVERIFY(playlist->running());
    }

    void lastItemStopsWithoutLoop()
    {
        fill({2, 3});
        playlist->setLoop(false);
        playlist->start();
        engine->finish();
        playlist->next();
        engine->finish();
        QSignalSpy running(playlist, &PlaylistController::runningChanged);
        playlist->next();
        QVERIFY(!playlist->running());
        QCOMPARE(running.count(), 1);
        QCOMPARE(playlist->currentIndex(), -1);
        QCOMPARE(switcher->programId(), 3); // o último fica no ar
        QVERIFY(playlist->remainingText().isEmpty());
    }

    void itemAlreadyOnProgramOnlyCountsTime()
    {
        switcher->cutDirect(2);
        const int transitions = int(engine->startedTransitions.size());
        fill({2, 3});
        playlist->start();
        QCOMPARE(engine->startedTransitions.size(), transitions);
        QCOMPARE(playlist->currentIndex(), 0);
        QVERIFY(playlist->remainingMs() > 0);
    }

    void chosenTransitionIsUsed()
    {
        fill({2, 3, 4});
        playlist->setTransition(Playlist::cutName());
        playlist->start();
        QCOMPARE(lastKind(), TransitionKind::Cut);
        QCOMPARE(switcher->programId(), 2); // o corte termina na hora

        playlist->setTransition(QStringLiteral("Merge"));
        playlist->next();
        QCOMPARE(lastKind(), TransitionKind::Merge);
        engine->finish();

        playlist->setTransition(QStringLiteral("Não existe"));
        playlist->next();
        QCOMPARE(lastKind(), TransitionKind::Fade); // nome perdido: Quick Play
    }

    void waitsForTheOperatorTransition()
    {
        fill({2, 3});
        playlist->setTransition(Playlist::cutName());
        playlist->start();
        // O operador começa um Fade para o 5 antes da vez do próximo item.
        switcher->selectPreview(5);
        switcher->quickPlay();
        const int transitions = int(engine->startedTransitions.size());
        playlist->next();
        QCOMPARE(engine->startedTransitions.size(), transitions); // esperando
        QCOMPARE(playlist->remainingMs(), 0);
        // A transição do operador levou o 5 ao ar: a Playlist pausa em vez de tirá-lo do ar.
        engine->finish();
        QCOMPARE(switcher->programId(), 5);
        QVERIFY(playlist->pausedByCut());
        playlist->resume();
        QCOMPARE(switcher->programId(), 3);
        QCOMPARE(playlist->currentIndex(), 1);
    }

    // --- Faixa nova: pausa, inserir, tocar daqui, Auto, desfazer ------------------------

    // Antes desta regra a Playlist tirava do ar o que o operador escolheu, no fim do tempo.
    void operatorCutPausesAndResumeAirsTheNextItem()
    {
        fill({2, 3, 4});
        playlist->setTransition(Playlist::cutName());
        playlist->start();
        QSignalSpy paused(playlist, &PlaylistController::pausedChanged);
        switcher->cutDirect(5);
        QVERIFY(playlist->paused());
        QVERIFY(playlist->pausedByCut());
        QCOMPARE(playlist->cutInputName(), QStringLiteral("Input 5"));
        QCOMPARE(paused.count(), 1);
        playlist->next(); // pular também sai da pausa
        QVERIFY(!playlist->paused());
        QCOMPARE(switcher->programId(), 3);
        switcher->cutDirect(1);
        QVERIFY(playlist->pausedByCut());
        playlist->resume();
        QCOMPARE(switcher->programId(), 4);
        QCOMPARE(playlist->currentIndex(), 2);
    }

    void previewAndItsOwnTransitionDoNotPause()
    {
        fill({2, 3});
        playlist->start();
        switcher->selectPreview(5);
        engine->finish(); // a transição da própria Playlist termina com o input dela no ar
        QCOMPARE(switcher->programId(), 2);
        QVERIFY(!playlist->paused());
    }

    void manualPauseFreezesTheTimeAndResumeContinues()
    {
        fill({2, 3});
        playlist->setDuration(0, QStringLiteral("2"));
        playlist->setTransition(Playlist::cutName());
        playlist->start();
        playlist->pause();
        QVERIFY(playlist->paused());
        QVERIFY(!playlist->pausedByCut());
        const int left = playlist->remainingMs();
        QTest::qWait(400);
        QCOMPARE(playlist->remainingMs(), left);
        QCOMPARE(playlist->currentIndex(), 0);
        playlist->resume();
        QVERIFY(!playlist->paused());
        QCOMPARE(playlist->currentIndex(), 0); // o mesmo item, com o que faltava
        QTRY_COMPARE_WITH_TIMEOUT(playlist->currentIndex(), 1, 3000);
    }

    void insertInputsAtAPositionKeepsTheOrder()
    {
        fill({1, 2});
        playlist->setTransition(Playlist::cutName());
        playlist->startAt(1); // input 2 no ar
        playlist->insertInputs({4, 99, 5}, 1);
        QCOMPARE(playlist->count(), 4);
        QCOMPARE(role(1, PlaylistModel::InputIdRole).toInt(), 4);
        QCOMPARE(role(2, PlaylistModel::InputIdRole).toInt(), 5);
        QCOMPARE(playlist->currentIndex(), 3); // o item no ar continua o mesmo
        QVERIFY(role(3, PlaylistModel::CurrentRole).toBool());
        playlist->insertInputs({3}, -1);
        QCOMPARE(role(4, PlaylistModel::InputIdRole).toInt(), 3);
    }

    void startAtStartsOrJumps()
    {
        fill({2, 3, 4});
        playlist->setTransition(Playlist::cutName());
        playlist->startAt(2);
        QVERIFY(playlist->running());
        QCOMPARE(switcher->programId(), 4);
        QCOMPARE(playlist->nextIndex(), 0);
        playlist->startAt(1);
        QCOMPARE(switcher->programId(), 3);
        playlist->startAt(9); // fora da lista: nada muda
        QCOMPARE(playlist->currentIndex(), 1);
        playlist->setLoop(false);
        playlist->startAt(2);
        QCOMPARE(playlist->nextIndex(), -1);
    }

    void videoEntersInAutoAndLastsTheVideo()
    {
        Input video = input(5);
        video.kind = InputKind::Video;
        inputs->replace(video);
        inputs->setMediaStatus(5, 0, 1500, 0);
        playlist->insertInputs({5, 2}, -1);
        QVERIFY(role(0, PlaylistModel::AutoRole).toBool());
        QVERIFY(role(0, PlaylistModel::VideoRole).toBool());
        QCOMPARE(role(0, PlaylistModel::MediaDurationRole).toString(), QStringLiteral("0:01"));
        QVERIFY(!role(1, PlaylistModel::AutoRole).toBool());
        playlist->setAuto(1, true); // não é vídeo: continua com o tempo
        QVERIFY(!role(1, PlaylistModel::AutoRole).toBool());
        playlist->setTransition(Playlist::cutName());
        playlist->start();
        QVERIFY(playlist->remainingMs() <= 1500);
        QTRY_COMPARE_WITH_TIMEOUT(playlist->currentIndex(), 1, 3000);
    }

    void autoWithoutTheVideoLengthUsesTheItemTime()
    {
        PlaylistEntry entry{5, 7000, true};
        QCOMPARE(entry.effectiveDurationMs(0), 7000);
        QCOMPARE(entry.effectiveDurationMs(134000), 134000);
        entry.autoDuration = false;
        QCOMPARE(entry.effectiveDurationMs(134000), 7000);
        Playlist value;
        value.entries = {entry, {2, 3000, true}};
        QCOMPARE(Playlist::fromMap(value.toMap()), value);
    }

    void applyDurationToAllCopiesTheTime()
    {
        fill({1, 2, 3});
        playlist->setDuration(1, QStringLiteral("30"));
        playlist->applyDurationToAll(1);
        for (int row = 0; row < 3; ++row)
            QCOMPARE(role(row, PlaylistModel::DurationRole).toString(), QStringLiteral("0:30"));
    }

    // --- Achados da revisão (cada um falhava antes da correção) ---------------------------

    void manualPauseWhileWaitingForTheOperatorDoesNotGetStuck()
    {
        fill({2, 3});
        playlist->setTransition(Playlist::cutName());
        playlist->start();
        switcher->selectPreview(5);
        switcher->runTransition(QStringLiteral("Fade")); // transição do operador
        playlist->next(); // a vez do item 1 chega no meio dela
        playlist->pause();
        engine->finish();
        playlist->resume();
        QCOMPARE(switcher->programId(), 3);
        QCOMPARE(playlist->currentIndex(), 1);
    }

    void operatorCutDuringAManualPauseIsRespected()
    {
        fill({2, 3, 4});
        playlist->setDuration(0, QStringLiteral("1"));
        playlist->setTransition(Playlist::cutName());
        playlist->start();
        playlist->pause();
        switcher->cutDirect(5);
        QVERIFY(playlist->pausedByCut());
        QTest::qWait(1300); // o tempo do item 0 teria acabado
        QCOMPARE(switcher->programId(), 5);
        playlist->resume();
        QCOMPARE(switcher->programId(), 3);
    }

    void undoOfTheItemOnAirLightsItAgain()
    {
        fill({2, 3, 4});
        playlist->setTransition(Playlist::cutName());
        playlist->startAt(1);
        playlist->remove(1);
        QCOMPARE(playlist->currentIndex(), -1);
        playlist->restoreRemoved();
        QCOMPARE(playlist->currentIndex(), 1);
        playlist->next();
        QCOMPARE(switcher->programId(), 4); // segue para o seguinte, não repete o mesmo
    }

    void chosenItemSurvivesAnOperatorCut()
    {
        fill({2, 3, 4, 1});
        playlist->setTransition(Playlist::cutName());
        playlist->start();
        switcher->selectPreview(5);
        switcher->quickPlay(); // o operador começa uma transição para o 5
        playlist->startAt(3); // e pede para tocar daqui: espera a transição
        engine->finish();
        QVERIFY(playlist->pausedByCut());
        playlist->resume();
        QCOMPARE(switcher->programId(), 1);
        QCOMPARE(playlist->currentIndex(), 3);
    }

    void deletedInputDoesNotReplaceTheUndo()
    {
        fill({1, 2, 3});
        playlist->remove(0); // input 1, por engano
        inputs->remove(3); // outro input apagado na grade
        QVERIFY(playlist->canRestore());
        playlist->restoreRemoved();
        QCOMPARE(role(0, PlaylistModel::InputIdRole).toInt(), 1);
    }

    void restoreRemovedPutsTheItemBack()
    {
        fill({1, 2, 3});
        playlist->setDuration(1, QStringLiteral("25"));
        QSignalSpy removed(playlist, &PlaylistController::removedChanged);
        playlist->remove(1);
        QVERIFY(playlist->canRestore());
        playlist->restoreRemoved();
        QVERIFY(!playlist->canRestore());
        QCOMPARE(removed.count(), 2);
        QCOMPARE(playlist->count(), 3);
        QCOMPARE(role(1, PlaylistModel::InputIdRole).toInt(), 2);
        QCOMPARE(role(1, PlaylistModel::DurationRole).toString(), QStringLiteral("0:25"));
    }

    void stopKeepsWhatIsOnAir()
    {
        fill({2, 3});
        playlist->start();
        engine->finish();
        playlist->stop();
        QVERIFY(!playlist->running());
        QCOMPARE(switcher->programId(), 2);
        QVERIFY(!role(0, PlaylistModel::CurrentRole).toBool());
        playlist->next(); // parada: nada
        QCOMPARE(switcher->programId(), 2);
    }

    void removingTheCurrentItemHandsOverToTheNext()
    {
        fill({2, 3, 4});
        playlist->setTransition(Playlist::cutName());
        playlist->start();
        playlist->next(); // item 1 (input 3) no ar
        QSignalSpy moved(playlist, &PlaylistController::positionChanged);
        playlist->remove(1);
        QVERIFY(playlist->running());
        // O que está no ar saiu da lista: nenhum item aceso, e não o anterior.
        QCOMPARE(playlist->currentIndex(), -1);
        QCOMPARE(moved.count(), 1);
        playlist->next();
        QCOMPARE(switcher->programId(), 4);
        QCOMPARE(playlist->currentIndex(), 1);
    }

    void removingTheCurrentFirstItemHandsOverToTheNewFirst()
    {
        fill({2, 3, 4});
        playlist->setTransition(Playlist::cutName());
        playlist->start(); // item 0 (input 2) no ar
        playlist->remove(0);
        QCOMPARE(playlist->currentIndex(), -1);
        playlist->remove(1); // input 4; o seguinte continua sendo o input 3
        playlist->next();
        QCOMPARE(switcher->programId(), 3);
        QCOMPARE(playlist->currentIndex(), 0);
    }

    void removingAllItemsStops()
    {
        fill({2});
        playlist->start();
        engine->finish();
        inputs->remove(2);
        QCOMPARE(playlist->count(), 0);
        QVERIFY(!playlist->running());
    }

    void moveKeepsTheCurrentItem()
    {
        fill({2, 3, 4});
        playlist->start();
        engine->finish();
        playlist->move(0, 2);
        QCOMPARE(playlist->currentIndex(), 2);
        QVERIFY(role(2, PlaylistModel::CurrentRole).toBool());
    }

    void resetStopsAndDropsMissingInputs()
    {
        fill({2});
        playlist->start();
        Playlist other;
        other.entries = {{4, 3000}, {42, 3000}};
        other.loop = false;
        playlist->reset(other);
        QVERIFY(!playlist->running());
        QCOMPARE(playlist->count(), 1);
        QCOMPARE(role(0, PlaylistModel::InputIdRole).toInt(), 4);
        QVERIFY(!playlist->loop());
    }
};

QTEST_MAIN(TestPlaylistController)
#include "tst_playlistcontroller.moc"
