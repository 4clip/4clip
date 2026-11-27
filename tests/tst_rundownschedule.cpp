#include "FakeEngine.h"
#include "InputModel.h"
#include "OverlayController.h"
#include "RundownController.h"
#include "RundownDetails.h"
#include "RundownEditor.h"
#include "RundownModel.h"
#include "RundownSchedule.h"
#include "RundownTimeline.h"
#include "SwitcherController.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Hora marcada dos blocos: horário do roteiro, aviso de atraso e o bloco indo ao ar na hora.
class TestRundownSchedule : public QObject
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

    static qint64 at(int hour, int minute, int second = 0)
    {
        return (qint64(hour) * 60 + minute) * Minute + qint64(second) * 1000;
    }

    // Início 19:30; itens 1..4 de 5 min nos inputs 1..4; bloco 1 = itens 3 e 4.
    static Rundown withBlock(int fixedMinute)
    {
        Rundown result;
        result.startMinute = 19 * 60 + 30;
        for (int i = 1; i <= 4; ++i)
            result.items.append({i, i, 5 * Minute, NoBlock, {}});
        result.items[2].block = result.items[3].block = 1;
        result.blocks = {{1, QStringLiteral("Palavra"), false, fixedMinute}};
        return result;
    }

    QVariant role(int row, int role) const { return rundown->items()->data(rundown->items()->index(row), role); }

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
        for (int id = 1; id <= 4; ++id) {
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

    // --- Domínio ------------------------------------------------------------------------

    void planAnchorsFixedBlockAndFlagsLate()
    {
        const QList<int> durations{5 * Minute, 5 * Minute, 5 * Minute, 5 * Minute};
        // 20:00: folga depois do item 2 (que acaba 19:40); o bloco começa na hora marcada.
        RundownTimeline::Plan plan = RundownTimeline::plan(withBlock(20 * 60), durations);
        QCOMPARE(plan.startsMs, (QList<qint64>{0, 5 * Minute, 30 * Minute, 35 * Minute}));
        QVERIFY(plan.lateBlocks.isEmpty());

        // 19:35: o item 2 só acaba 19:40, então o bloco está atrasado, mas fica na hora marcada.
        plan = RundownTimeline::plan(withBlock(19 * 60 + 35), durations);
        QCOMPARE(plan.startsMs, (QList<qint64>{0, 5 * Minute, 5 * Minute, 10 * Minute}));
        QCOMPARE(plan.lateBlocks, (QSet<RundownBlockId>{1}));
    }

    void dueBlocksOnlyInsideWindowAcrossMidnight()
    {
        const Rundown start = withBlock(0);
        QCOMPARE(RundownTimeline::dueBlocks(start, at(23, 59, 59), at(0, 0, 0)), (QList<RundownBlockId>{1}));
        QVERIFY(RundownTimeline::dueBlocks(start, at(0, 0, 0), at(0, 0, 1)).isEmpty());
        QVERIFY(RundownTimeline::dueBlocks(withBlock(NoFixedMinute), at(23, 0), at(23, 59)).isEmpty());
    }

    void editorValidatesAndSplitDoesNotCopyFixedTime()
    {
        Rundown start = withBlock(NoFixedMinute);
        RundownEditor editor(start);
        QVERIFY(editor.setFixedMinute(1, 20 * 60));
        QVERIFY(!editor.setFixedMinute(1, 20 * 60));
        QVERIFY(!editor.setFixedMinute(1, Rundown::MinutesPerDay));
        QVERIFY(!editor.setFixedMinute(9, 20 * 60));

        // Item 1 no meio do bloco (entre 3 e 4): o pedaço de trás vira outro bloco sem hora.
        start.items.move(0, 2);
        editor.normalize();
        QCOMPARE(start.blocks.size(), 2);
        QCOMPARE(start.blocks.at(0).fixedMinute, 20 * 60);
        QCOMPARE(start.blocks.at(1).fixedMinute, NoFixedMinute);
    }

    void serializationKeepsFixedTimeAndDropsInvalid()
    {
        const Rundown start = withBlock(20 * 60 + 15);
        QCOMPARE(Rundown::fromMap(start.toMap()), start);
        QVERIFY(!withBlock(NoFixedMinute).toMap().value(QStringLiteral("blocks")).toList().first().toMap().contains(
            QStringLiteral("fixedMinute")));

        QVariantMap map = start.toMap();
        QVariantList blocks = map.value(QStringLiteral("blocks")).toList();
        QVariantMap block = blocks.first().toMap();
        block.insert(QStringLiteral("fixedMinute"), 5000);
        blocks[0] = block;
        map.insert(QStringLiteral("blocks"), blocks);
        QCOMPARE(Rundown::fromMap(map).blocks.first().fixedMinute, NoFixedMinute);
    }

    // --- Controlador e modelo -----------------------------------------------------------

    void setBlockFixedTimeShowsInModel()
    {
        rundown->reset(withBlock(NoFixedMinute));
        QCOMPARE(role(2, RundownModel::BlockFixedTimeRole).toString(), QString());
        QSignalSpy changed(rundown, &RundownController::changed);

        QVERIFY(rundown->details()->setBlockStartTime(1, QStringLiteral("20:00")));
        QCOMPARE(role(2, RundownModel::BlockFixedTimeRole).toString(), QStringLiteral("20:00"));
        QCOMPARE(role(2, RundownModel::BlockTimeRole).toString(), QStringLiteral("20:00–20:10"));
        QVERIFY(!role(2, RundownModel::BlockLateRole).toBool());
        QCOMPARE(changed.size(), 1);

        QVERIFY(rundown->details()->setBlockStartTime(1, QStringLiteral("20:00"))); // igual: nada muda
        QCOMPARE(changed.size(), 1);
        QVERIFY(!rundown->details()->setBlockStartTime(1, QStringLiteral("25:00")));
        QVERIFY(!rundown->details()->setBlockStartTime(9, QStringLiteral("20:00")));

        QVERIFY(rundown->details()->setBlockStartTime(1, QStringLiteral("19:35")));
        QVERIFY(role(2, RundownModel::BlockLateRole).toBool());

        QVERIFY(rundown->details()->setBlockStartTime(1, QStringLiteral("  ")));
        QCOMPARE(role(2, RundownModel::BlockFixedTimeRole).toString(), QString());
        QCOMPARE(role(2, RundownModel::BlockTimeRole).toString(), QStringLiteral("19:40–19:50"));
        QVERIFY(!role(2, RundownModel::BlockLateRole).toBool());
    }

    void fixedTimeTakesFirstItemOfBlock()
    {
        rundown->reset(withBlock(20 * 60));
        tickTo(at(19, 59, 59));
        QCOMPARE(switcher->programId(), NoInput);
        tickTo(at(20, 0, 0));
        engine->finish();
        QCOMPARE(switcher->programId(), 3);
        QCOMPARE(rundown->items()->data(rundown->items()->index(2), RundownModel::OnAirRole).toBool(), true);

        // A hora marcada só dispara na passagem: outro segundo não leva ao ar de novo.
        rundown->take(1);
        engine->finish();
        tickTo(at(20, 0, 1));
        QCOMPARE(switcher->programId(), 1);
    }

    void fixedTimeIgnoredWhenBlockStartedOrPassed()
    {
        rundown->reset(withBlock(20 * 60));
        rundown->take(4); // já no bloco
        engine->finish();
        tickTo(at(20, 0, 0));
        QCOMPARE(switcher->programId(), 4);
    }

    // Preset aberto depois da hora ou computador que dormiu: nada que ficou para trás dispara.
    void fixedTimeIgnoresBigClockJumps()
    {
        rundown->reset(withBlock(20 * 60));
        nowMs = at(19, 50);
        rundown->schedule()->setNow([this] { return nowMs; });
        tickTo(at(20, 5));
        QCOMPARE(switcher->programId(), NoInput);
    }
};

QTEST_MAIN(TestRundownSchedule)
#include "tst_rundownschedule.moc"
