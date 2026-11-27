#include "FakeEngine.h"
#include "InputModel.h"
#include "OverlayController.h"
#include "RundownAirTimer.h"
#include "RundownController.h"
#include "RundownDetails.h"
#include "RundownModel.h"
#include "RundownSchedule.h"
#include "RundownTimeline.h"
#include "SwitcherController.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Ajustes de item e bloco da Programação: hora de início e de fim, tempo no ar, overlays que
// entram com o item e arrastar para reordenar dentro do bloco e blocos inteiros.
class TestRundownItemSettings : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    RundownController *rundown = nullptr;
    qint64 nowMs = 0;

    static constexpr int Minute = 60 * 1000;
    static constexpr InputId Speaker = 6; // lower third com o nome do pregador
    static constexpr InputId Logo = 7;

    static qint64 at(int hour, int minute, int second = 0)
    {
        return (qint64(hour) * 60 + minute) * Minute + qint64(second) * 1000;
    }

    // Início 19:30; itens 1..n nos inputs 1..n, 5 min cada, fora de bloco.
    static Rundown plain(int count)
    {
        Rundown result;
        result.startMinute = 19 * 60 + 30;
        for (int i = 1; i <= count; ++i)
            result.items.append({i, i, 5 * Minute, NoBlock, {}});
        return result;
    }

    // plain(5) com o bloco 1 = itens 2 e 3 e o bloco 2 = itens 4 e 5.
    static Rundown twoBlocks()
    {
        Rundown result = plain(5);
        result.blocks = {{1, QStringLiteral("Louvor"), false, NoFixedMinute},
                         {2, QStringLiteral("Palavra"), false, NoFixedMinute}};
        result.items[1].block = result.items[2].block = 1;
        result.items[3].block = result.items[4].block = 2;
        return result;
    }

    QList<RundownItemId> order() const { return rundown->items()->order(); }
    QList<RundownBlockId> blocks() const
    {
        QList<RundownBlockId> list;
        for (const RundownItem &item : rundown->rundown().items)
            list.append(item.block);
        return list;
    }
    QVariant role(int row, int role) const { return rundown->items()->data(rundown->items()->index(row), role); }
    RundownDetails *details() const { return rundown->details(); }

    void takeAndFinish(RundownItemId id)
    {
        rundown->take(id);
        engine->finish();
    }

    void tickTo(qint64 ms)
    {
        nowMs = ms;
        rundown->schedule()->check();
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        QList<Input> list;
        for (int id = 1; id <= 7; ++id) {
            Input input;
            input.id = id;
            input.name = QStringLiteral("Input %1").arg(id);
            list.append(input);
        }
        inputs->setInputs(list);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        rundown = new RundownController(inputs, switcher, overlays, this);
        switcher->reset(NoInput, NoInput);
        nowMs = at(19, 0);
        rundown->schedule()->setNow([this] { return nowMs; });
    }

    void cleanup()
    {
        delete rundown;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
    }

    // --- Arrastar ------------------------------------------------------------------------

    // Antes, soltar um item sobre outro do mesmo bloco não mudava nada (ficava "do lado de onde
    // veio", que é onde ele já estava): não dava para trocar a ordem dentro do bloco.
    void dropOnItemOfSameBlockSwapsSides()
    {
        rundown->reset(twoBlocks());
        rundown->dropOn(2, 3); // veio da esquerda: passa para depois do alvo
        QCOMPARE(order(), (QList<RundownItemId>{1, 3, 2, 4, 5}));
        QCOMPARE(blocks(), (QList<RundownBlockId>{0, 1, 1, 2, 2}));

        rundown->dropOn(2, 3); // agora vem da direita: volta para antes
        QCOMPARE(order(), (QList<RundownItemId>{1, 2, 3, 4, 5}));
        QCOMPARE(rundown->rundown().blocks.size(), 2);
    }

    void moveBlockMovesAllItemsTogether()
    {
        rundown->reset(twoBlocks());
        QSignalSpy moved(rundown->items(), &QAbstractItemModel::rowsMoved);
        QSignalSpy reset(rundown->items(), &QAbstractItemModel::modelReset);

        rundown->moveBlock(2, 0); // Palavra para o começo
        QCOMPARE(order(), (QList<RundownItemId>{4, 5, 1, 2, 3}));
        QCOMPARE(blocks(), (QList<RundownBlockId>{2, 2, 0, 1, 1}));
        QVERIFY(!moved.isEmpty());
        QCOMPARE(reset.size(), 0);

        rundown->moveBlock(2, rundown->count()); // para o fim
        QCOMPARE(order(), (QList<RundownItemId>{1, 2, 3, 4, 5}));

        // Destino no meio do bloco Louvor: vai para antes dele (blocos não se misturam).
        rundown->moveBlock(2, 2);
        QCOMPARE(order(), (QList<RundownItemId>{1, 4, 5, 2, 3}));
        QCOMPARE(rundown->rundown().blocks.size(), 2);
    }

    void moveBlockIgnoresOwnPositionAndUnknownBlock()
    {
        rundown->reset(twoBlocks());
        QSignalSpy changed(rundown, &RundownController::changed);
        rundown->moveBlock(1, 1);
        rundown->moveBlock(1, 2);
        rundown->moveBlock(1, 3);
        rundown->moveBlock(9, 0);
        QCOMPARE(changed.size(), 0);
        QCOMPARE(order(), (QList<RundownItemId>{1, 2, 3, 4, 5}));
    }

    // --- Preset --------------------------------------------------------------------------

    void newSettingsSurviveSaveAndOldPresetsLoad()
    {
        Rundown start = twoBlocks();
        start.items[0].fixedMinute = 18 * 60;
        start.items[0].airLimitMs = 5 * Minute;
        start.items[1].overlays = {Speaker, NoInput, NoInput, Logo};
        start.blocks[0].endMinute = 20 * 60 + 30;
        QCOMPARE(Rundown::fromMap(start.toMap()), start);

        QVariantMap old = twoBlocks().toMap();
        const Rundown loaded = Rundown::fromMap(old);
        QCOMPARE(loaded.items.first().fixedMinute, NoFixedMinute);
        QCOMPARE(loaded.items.first().airLimitMs, 0);
        QVERIFY(!loaded.items.first().hasOverlays());
        QCOMPARE(loaded.blocks.first().endMinute, NoFixedMinute);
    }

    // --- Horários --------------------------------------------------------------------------

    void itemStartTimeAnchorsPlanAndFlagsLate()
    {
        rundown->reset(plain(3));
        QVERIFY(details()->setItemStartTime(3, QStringLiteral("20:00")));
        QCOMPARE(role(2, RundownModel::FixedTimeRole).toString(), QStringLiteral("20:00"));
        QCOMPARE(role(2, RundownModel::StartTimeRole).toString(), QStringLiteral("20:00"));
        QCOMPARE(role(2, RundownModel::EndTimeRole).toString(), QStringLiteral("20:05"));
        QVERIFY(!role(2, RundownModel::LateRole).toBool());

        QVERIFY(details()->setItemStartTime(3, QStringLiteral("19:35"))); // o item 2 acaba 19:40
        QVERIFY(role(2, RundownModel::LateRole).toBool());

        QVERIFY(!details()->setItemStartTime(3, QStringLiteral("25:00")));
        QVERIFY(!details()->setItemStartTime(9, QStringLiteral("20:00")));
        QVERIFY(details()->setItemStartTime(3, QString()));
        QCOMPARE(role(2, RundownModel::FixedTimeRole).toString(), QString());
        QCOMPARE(role(2, RundownModel::StartTimeRole).toString(), QStringLiteral("19:40"));
    }

    void itemStartTimeTakesItemOnlyOnce()
    {
        Rundown start = plain(3);
        start.items[1].fixedMinute = 20 * 60;
        rundown->reset(start);
        tickTo(at(19, 59, 59));
        QCOMPARE(switcher->programId(), NoInput);
        tickTo(at(20, 0, 0));
        engine->finish();
        QCOMPARE(switcher->programId(), 2);

        // O operador já passou do item: a programação não volta sozinha.
        takeAndFinish(3);
        nowMs = at(19, 59, 59);
        rundown->schedule()->setNow([this] { return nowMs; });
        tickTo(at(20, 0, 0));
        QCOMPARE(switcher->programId(), 3);
    }

    void blockEndTimeAnchorsWhatComesAfter()
    {
        Rundown start = twoBlocks(); // Louvor = itens 2 e 3: 19:35–19:45
        rundown->reset(start);
        QVERIFY(details()->setBlockEndTime(1, QStringLiteral("20:00")));
        QCOMPARE(role(1, RundownModel::BlockEndTimeRole).toString(), QStringLiteral("20:00"));
        QCOMPARE(role(1, RundownModel::BlockTimeRole).toString(), QStringLiteral("19:35–20:00"));
        QCOMPARE(role(3, RundownModel::StartTimeRole).toString(), QStringLiteral("20:00"));
        QVERIFY(!role(1, RundownModel::BlockOverrunRole).toBool());

        QVERIFY(details()->setBlockEndTime(1, QStringLiteral("19:40")));
        QVERIFY(role(1, RundownModel::BlockOverrunRole).toBool());
        QCOMPARE(role(3, RundownModel::StartTimeRole).toString(), QStringLiteral("19:40"));

        QVERIFY(!details()->setBlockEndTime(1, QStringLiteral("abc")));
        QVERIFY(details()->setBlockEndTime(1, QStringLiteral(" ")));
        QCOMPARE(role(1, RundownModel::BlockTimeRole).toString(), QStringLiteral("19:35–19:45"));
    }

    void blockEndTimeMovesOnOnlyWhileBlockIsOnAir()
    {
        Rundown start = twoBlocks();
        start.blocks[0].endMinute = 20 * 60;
        rundown->reset(start);
        takeAndFinish(3); // último do Louvor no ar
        tickTo(at(19, 59, 59));
        tickTo(at(20, 0, 0));
        engine->finish();
        QCOMPARE(switcher->programId(), 4); // primeiro depois do bloco

        // Fora do bloco: a hora de fim não muda nada.
        takeAndFinish(1);
        nowMs = at(19, 59, 59);
        rundown->schedule()->setNow([this] { return nowMs; });
        tickTo(at(20, 0, 0));
        QCOMPARE(switcher->programId(), 1);
    }

    void blockStartTimeEditedFromDetails()
    {
        rundown->reset(twoBlocks());
        QVERIFY(details()->setBlockStartTime(2, QStringLiteral("21:00")));
        QCOMPARE(details()->block(2).value(QStringLiteral("startTime")).toString(), QStringLiteral("21:00"));
        QCOMPARE(details()->block(2).value(QStringLiteral("endTime")).toString(), QString());
        QVERIFY(details()->block(9).isEmpty());
    }

    // --- Tempo no ar -----------------------------------------------------------------------

    void airLimitIsOptionalAndDrivesDuration()
    {
        rundown->reset(plain(2));
        inputs->setMediaStatus(1, 0, 8 * Minute, int(MediaState::Playing)); // vídeo de 8 min
        QCOMPARE(role(0, RundownModel::AirLimitRole).toString(), QString());
        QCOMPARE(role(0, RundownModel::DurationRole).toString(), QStringLiteral("8:00"));

        QVERIFY(details()->setItemAirLimit(1, QStringLiteral("5")));
        QCOMPARE(role(0, RundownModel::AirLimitRole).toString(), QStringLiteral("5:00"));
        QCOMPARE(role(0, RundownModel::DurationRole).toString(), QStringLiteral("5:00"));
        QCOMPARE(role(1, RundownModel::StartTimeRole).toString(), QStringLiteral("19:35"));

        QVERIFY(!details()->setItemAirLimit(1, QStringLiteral("x")));
        QVERIFY(details()->setItemAirLimit(1, QString()));
        QCOMPARE(role(0, RundownModel::AirLimitRole).toString(), QString());
        QCOMPARE(role(0, RundownModel::DurationRole).toString(), QStringLiteral("8:00"));
    }

    void airLimitTakesNextItemWhenTimeIsUp()
    {
        Rundown start = plain(3);
        start.items[0].airLimitMs = 40;
        rundown->reset(start);
        takeAndFinish(1);
        QVERIFY(rundown->airTimer()->counting());
        QTRY_VERIFY(switcher->transitioning());
        engine->finish();
        QCOMPARE(switcher->programId(), 2);
        QVERIFY(!rundown->airTimer()->counting()); // o item 2 não tem tempo no ar
    }

    void airLimitStopsWhenOperatorSwitchesAway()
    {
        Rundown start = plain(3);
        start.items[0].airLimitMs = 40;
        rundown->reset(start);
        takeAndFinish(1);
        takeAndFinish(3);
        QVERIFY(!rundown->airTimer()->counting());
        QTest::qWait(80);
        QCOMPARE(switcher->programId(), 3);
    }

    void airLimitOnLastItemKeepsItOnAir()
    {
        Rundown start = plain(1);
        start.items[0].airLimitMs = 20;
        rundown->reset(start);
        takeAndFinish(1);
        QTest::qWait(60);
        QVERIFY(!switcher->transitioning());
        QCOMPARE(switcher->programId(), 1);
    }

    // Editar o tempo do item no ar, ou abrir um preset com o item já no program, não conta.
    void editingOrOpeningNeverStartsTheAirTimer()
    {
        rundown->reset(plain(2));
        takeAndFinish(1);
        QVERIFY(details()->setItemAirLimit(1, QStringLiteral("0:01")));
        QVERIFY(!rundown->airTimer()->counting());

        Rundown timed = plain(2);
        timed.items[0].airLimitMs = 1000;
        rundown->reset(timed);
        QCOMPARE(rundown->items()->data(rundown->items()->index(0), RundownModel::OnAirRole).toBool(), true);
        QVERIFY(!rundown->airTimer()->counting());
    }

    // --- Overlays --------------------------------------------------------------------------

    void overlaysEnterWithItemAndLeaveWithIt()
    {
        Rundown start = plain(3);
        start.items[1].overlays = {Speaker, NoInput, NoInput, NoInput};
        rundown->reset(start);
        takeAndFinish(1);
        QCOMPARE(overlays->channels().at(0), NoInput);

        rundown->take(2);
        QCOMPARE(overlays->channels().at(0), NoInput); // só quando vai ao ar, no fim da transição
        engine->finish();
        QCOMPARE(overlays->channels().at(0), Speaker);

        takeAndFinish(3);
        QCOMPARE(overlays->channels().at(0), NoInput);
    }

    void sharedOverlayStaysBetweenItemsAndOtherChannelsAreLeftAlone()
    {
        Rundown start = plain(3);
        start.items[0].overlays = {Speaker, NoInput, NoInput, NoInput};
        start.items[1].overlays = {Speaker, NoInput, NoInput, NoInput};
        rundown->reset(start);
        overlays->toggle(3, Logo); // logo do operador no OV4
        takeAndFinish(1);
        engine->overlayCalls.clear();

        takeAndFinish(2);
        QVERIFY(engine->overlayCalls.isEmpty()); // não pisca
        takeAndFinish(3);
        QCOMPARE(overlays->channels().at(0), NoInput);
        QCOMPARE(overlays->channels().at(3), Logo);
    }

    void overlayChangedByOperatorIsNotTurnedOff()
    {
        Rundown start = plain(2);
        start.items[0].overlays = {Speaker, NoInput, NoInput, NoInput};
        rundown->reset(start);
        takeAndFinish(1);
        overlays->toggle(0, Logo); // o operador trocou o OV1
        takeAndFinish(2);
        QCOMPARE(overlays->channels().at(0), Logo);
    }

    // "Os overlays só servem para quando ele for ao ar e não na hora."
    void editingOverlaysNeverTouchesTheAir()
    {
        rundown->reset(plain(2));
        takeAndFinish(1);
        engine->overlayCalls.clear();
        details()->setItemOverlay(1, 0, Speaker);
        QCOMPARE(rundown->rundown().items.first().overlays.at(0), Speaker);
        QVERIFY(engine->overlayCalls.isEmpty());

        // Preset aberto com o item já no program: nada liga.
        Rundown withOverlay = plain(2);
        withOverlay.items[0].overlays = {NoInput, Logo, NoInput, NoInput};
        rundown->reset(withOverlay);
        QVERIFY(engine->overlayCalls.isEmpty());
    }

    void overlayDetailsValidateInput()
    {
        rundown->reset(plain(2));
        details()->setItemOverlay(1, 0, 1);  // o próprio input
        details()->setItemOverlay(1, 4, Speaker); // canal que não existe
        details()->setItemOverlay(1, 0, 77); // input que não existe
        QVERIFY(!rundown->rundown().items.first().hasOverlays());

        details()->setItemOverlay(1, 2, Speaker);
        QCOMPARE(role(0, RundownModel::OverlayCountRole).toInt(), 1);
        const QVariantList shown = details()->item(1).value(QStringLiteral("overlays")).toList();
        QCOMPARE(shown, (QVariantList{NoInput, NoInput, Speaker, NoInput}));

        const QVariantList choices = details()->overlayChoices(1);
        QCOMPARE(choices.size(), 6); // os 7 inputs menos o do item
        QCOMPARE(choices.first().toMap().value(QStringLiteral("id")).toInt(), 2);
        QCOMPARE(choices.first().toMap().value(QStringLiteral("name")).toString(), QStringLiteral("02 · Input 2"));

        details()->setItemOverlay(1, 2, NoInput);
        QCOMPARE(role(0, RundownModel::OverlayCountRole).toInt(), 0);
    }

    void deletedOverlayInputLeavesItem()
    {
        Rundown start = plain(2);
        start.items[0].overlays = {Speaker, NoInput, NoInput, NoInput};
        rundown->reset(start);
        QVERIFY(inputs->remove(Speaker));
        QCOMPARE(order(), (QList<RundownItemId>{1, 2}));
        QVERIFY(!rundown->rundown().items.first().hasOverlays());
    }
};

QTEST_GUILESS_MAIN(TestRundownItemSettings)
#include "tst_rundownitemsettings.moc"
