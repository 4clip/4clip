#include "FakeEngine.h"
#include "InputModel.h"
#include "RundownController.h"
#include "RundownCues.h"
#include "RundownEditor.h"
#include "RundownModel.h"
#include "RundownTime.h"
#include "SwitcherController.h"

#include <QHash>
#include <QSet>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace take;
using take::test::FakeEngine;

namespace {

// Plugin de mentira para os pedidos da Programação: ofertas fixas por input; registra o que
// rodou e em que estado o switcher estava (o pedido tem de rodar antes do corte).
class FakeRundownCues final : public RundownCues
{
public:
    QList<RundownCue> offers(InputId input) const override { return byInput.value(input); }
    bool run(InputId input, const RundownCue &cue) override
    {
        ran.append({input, cue.key});
        programWhenRan.append(switcher ? switcher->programId() : NoInput);
        return accept;
    }

    static RundownCue cue(int hymn, const QString &label)
    {
        return {QStringLiteral("meuhinario.cue"), {{QStringLiteral("hymn"), hymn}},
                QStringLiteral("hymn:%1").arg(hymn), label};
    }

    QHash<InputId, QList<RundownCue>> byInput;
    QList<QPair<InputId, QString>> ran;
    QList<InputId> programWhenRan;
    SwitcherController *switcher = nullptr;
    bool accept = true;
};

} // namespace

// Programação: edição (adicionar, mover, agrupar), horários, seleção, no ar/próximo e avançar sozinho.
class TestRundownController : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    RundownController *rundown = nullptr;
    std::unique_ptr<FakeRundownCues> cues;

    static constexpr int Minute = 60 * 1000;

    // Itens 1..n apontando para os inputs 1..n, fora de bloco, 5 min cada.
    static Rundown plain(int count)
    {
        Rundown result;
        result.startMinute = 19 * 60 + 30;
        for (int i = 1; i <= count; ++i)
            result.items.append({i, i, 5 * Minute, NoBlock, {}});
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
    static Input input(InputId id, const QString &name)
    {
        Input result;
        result.id = id;
        result.name = name;
        return result;
    }
    QVariant role(int row, int role) const { return rundown->items()->data(rundown->items()->index(row), role); }

    void finishTransition() { engine->finish(); }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        QList<Input> list;
        for (int id = 1; id <= 5; ++id)
            list.append(input(id, QStringLiteral("Input %1").arg(id)));
        inputs->setInputs(list);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        rundown = new RundownController(inputs, switcher, this);
        switcher->reset(NoInput, NoInput);
        cues = std::make_unique<FakeRundownCues>();
        cues->switcher = switcher;
        cues->byInput.insert(3, {FakeRundownCues::cue(15, QStringLiteral("Hino 15 · Castelo forte")),
                                FakeRundownCues::cue(42, QStringLiteral("Hino 42 · Grandioso és tu"))});
        rundown->setCues(cues.get());
    }

    void cleanup()
    {
        delete rundown;
        cues.reset();
        delete switcher;
        delete inputs;
        delete engine;
    }

    // --- Edição -------------------------------------------------------------------------

    void addAppendsValidInputsOnly()
    {
        rundown->addInput(2);
        rundown->addInput(99);
        rundown->addInput(2);
        QCOMPARE(rundown->count(), 2);
        QCOMPARE(order(), (QList<RundownItemId>{1, 2}));
        QCOMPARE(role(0, RundownModel::NameRole).toString(), QStringLiteral("Input 2"));
        QCOMPARE(role(0, RundownModel::NumberRole).toInt(), 2);
    }

    void removeDropsItemAndEmptyBlock()
    {
        Rundown start = plain(3);
        start.blocks = {{7, QStringLiteral("Avisos"), false}};
        start.items[2].block = 7;
        rundown->reset(start);
        rundown->remove(3);
        QCOMPARE(order(), (QList<RundownItemId>{1, 2}));
        QVERIFY(rundown->rundown().blocks.isEmpty());
    }

    void moveReordersWithRowMovesNotReset()
    {
        rundown->reset(plain(4));
        QSignalSpy moved(rundown->items(), &QAbstractItemModel::rowsMoved);
        QSignalSpy reset(rundown->items(), &QAbstractItemModel::modelReset);
        rundown->move(4, 1, NoBlock);
        QCOMPARE(order(), (QList<RundownItemId>{1, 4, 2, 3}));
        rundown->move(1, 4, NoBlock);
        QCOMPARE(order(), (QList<RundownItemId>{4, 2, 3, 1}));
        QCOMPARE(moved.size(), 2);
        QCOMPARE(reset.size(), 0);
    }

    // Entre dois itens do mesmo bloco o item entra no bloco; na borda, só se pedir o bloco.
    void moveJoinsOrLeavesBlocksByPosition()
    {
        Rundown start = plain(5);
        start.blocks = {{1, QStringLiteral("B"), false}};
        start.items[1].block = start.items[2].block = 1; // itens 2 e 3
        rundown->reset(start);

        rundown->move(5, 2, NoBlock); // entre 2 e 3
        QCOMPARE(order(), (QList<RundownItemId>{1, 2, 5, 3, 4}));
        QCOMPARE(blocks(), (QList<RundownBlockId>{0, 1, 1, 1, 0}));

        rundown->move(4, 4, 1); // logo depois do 3, pedindo o bloco
        QCOMPARE(blocks(), (QList<RundownBlockId>{0, 1, 1, 1, 1}));

        rundown->move(2, 0, NoBlock); // para fora
        QCOMPARE(order(), (QList<RundownItemId>{2, 1, 5, 3, 4}));
        QCOMPARE(blocks(), (QList<RundownBlockId>{0, 0, 1, 1, 1}));

        rundown->move(4, 2, NoBlock); // na borda de fora do bloco: sai
        QCOMPARE(order(), (QList<RundownItemId>{2, 1, 4, 5, 3}));
        QCOMPARE(blocks(), (QList<RundownBlockId>{0, 0, 0, 1, 1}));
    }

    void dropOnLooseItemCreatesBlockWithBoth()
    {
        rundown->reset(plain(4));
        rundown->dropOn(4, 2); // veio da direita: fica depois do alvo
        QCOMPARE(order(), (QList<RundownItemId>{1, 2, 4, 3}));
        QCOMPARE(blocks(), (QList<RundownBlockId>{0, 1, 1, 0}));
        QCOMPARE(rundown->rundown().blocks.constFirst().name, QStringLiteral("Bloco 1"));

        rundown->dropOn(1, 4); // veio da esquerda: fica antes do alvo, no bloco dele
        QCOMPARE(order(), (QList<RundownItemId>{2, 1, 4, 3}));
        QCOMPARE(blocks(), (QList<RundownBlockId>{1, 1, 1, 0}));
        QCOMPARE(rundown->rundown().blocks.size(), 1);
    }

    // Itens não consecutivos são juntados logo depois do primeiro selecionado.
    void groupGathersSelectionAfterFirst()
    {
        rundown->reset(plain(5));
        rundown->click(2, 0);
        rundown->click(5, Qt::ControlModifier);
        rundown->click(4, Qt::ControlModifier);
        QCOMPARE(rundown->selectedCount(), 3);
        QVERIFY(!rundown->canUngroup());

        rundown->groupSelected();
        QCOMPARE(order(), (QList<RundownItemId>{1, 2, 4, 5, 3}));
        QCOMPARE(blocks(), (QList<RundownBlockId>{0, 1, 1, 1, 0}));
        QVERIFY(rundown->canUngroup());
    }

    void ungroupFromMiddleSplitsBlock()
    {
        Rundown start = plain(4);
        start.blocks = {{1, QStringLiteral("Louvor"), true}};
        for (RundownItem &item : start.items)
            item.block = 1;
        rundown->reset(start);

        rundown->click(2, 0);
        rundown->ungroupSelected();
        const Rundown &result = rundown->rundown();
        QCOMPARE(result.items.at(1).block, NoBlock);
        QCOMPARE(result.items.at(0).block, 1);
        QVERIFY(result.items.at(2).block != NoBlock && result.items.at(2).block != 1);
        QCOMPARE(result.items.at(3).block, result.items.at(2).block);
        const RundownBlock *tail = result.block(result.items.at(2).block);
        QCOMPARE(tail->name, QStringLiteral("Louvor"));
        QVERIFY(tail->autoAdvance);
    }

    void shiftClickSelectsRange()
    {
        rundown->reset(plain(5));
        rundown->click(4, 0);
        rundown->click(2, Qt::ShiftModifier);
        QCOMPARE(rundown->selectedCount(), 3);
        QVERIFY(role(1, RundownModel::SelectedRole).toBool());
        QVERIFY(!role(4, RundownModel::SelectedRole).toBool());
        rundown->clearSelection();
        QCOMPARE(rundown->selectedCount(), 0);
    }

    void renameAndAutoAdvanceChangeBlock()
    {
        rundown->reset(plain(2));
        rundown->dropOn(2, 1);
        const RundownBlockId block = rundown->rundown().blocks.constFirst().id;
        rundown->renameBlock(block, QStringLiteral("  Abertura "));
        rundown->renameBlock(block, QStringLiteral("   "));
        rundown->setBlockAutoAdvance(block, true);
        QCOMPARE(role(0, RundownModel::BlockNameRole).toString(), QStringLiteral("Abertura"));
        QVERIFY(role(1, RundownModel::BlockAutoAdvanceRole).toBool());
    }

    void deletedInputLeavesRundown()
    {
        rundown->reset(plain(4));
        rundown->click(3, 0);
        QVERIFY(inputs->remove(3));
        QCOMPARE(order(), (QList<RundownItemId>{1, 2, 4}));
        QCOMPARE(rundown->selectedCount(), 0);

        inputs->setInputs({input(1, QStringLiteral("Só um"))});
        QCOMPARE(order(), (QList<RundownItemId>{1}));
    }

    void resetNormalizesBrokenPresets()
    {
        Rundown broken = plain(3);
        broken.items[1].id = 1;      // id repetido
        broken.items[2].block = 42;  // bloco que não existe
        broken.items.append({9, 77, 0, NoBlock, {}}); // input que não existe
        rundown->reset(broken);
        QCOMPARE(rundown->count(), 3);
        const QList<RundownItemId> ids = order();
        QCOMPARE(QSet<RundownItemId>(ids.cbegin(), ids.cend()).size(), 3);
        QCOMPARE(blocks(), (QList<RundownBlockId>{0, 0, 0}));
    }

    void serializationRoundTrips()
    {
        Rundown start = plain(3);
        start.blocks = {{2, QStringLiteral("Palavra"), true}};
        start.items[1].block = start.items[2].block = 2;
        QCOMPARE(Rundown::fromMap(start.toMap()), start);
    }

    // --- Horários -----------------------------------------------------------------------

    void blockTimesFollowStartAndDurations()
    {
        Rundown start = plain(4);
        start.blocks = {{1, QStringLiteral("B"), false}};
        start.items[1].block = start.items[2].block = 1;
        rundown->reset(start);
        QCOMPARE(rundown->startTime(), QStringLiteral("19:30"));
        QCOMPARE(role(1, RundownModel::BlockTimeRole).toString(), QStringLiteral("19:35–19:45"));

        // Mídia com duração conhecida manda; o item 2 passa a durar 2:40.
        inputs->setMediaStatus(2, 0, 160 * 1000, int(MediaState::Playing));
        QCOMPARE(role(1, RundownModel::DurationRole).toString(), QStringLiteral("2:40"));
        QVERIFY(role(1, RundownModel::HasMediaRole).toBool());
        QCOMPARE(role(2, RundownModel::BlockTimeRole).toString(), QStringLiteral("19:35–19:42"));

        QVERIFY(rundown->setStartTime(QStringLiteral("23:55")));
        QVERIFY(!rundown->setStartTime(QStringLiteral("25:00")));
        QCOMPARE(role(1, RundownModel::BlockTimeRole).toString(), QStringLiteral("00:00–00:07"));

        QVERIFY(rundown->setPlannedDuration(3, QStringLiteral("1:30")));
        QVERIFY(!rundown->setPlannedDuration(3, QStringLiteral("abc")));
        QCOMPARE(role(2, RundownModel::DurationRole).toString(), QStringLiteral("1:30"));
    }

    void timeParsing_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<int>("ms");
        QTest::newRow("minutos") << QStringLiteral("5") << 5 * Minute;
        QTest::newRow("m:ss") << QStringLiteral("4:30") << 270 * 1000;
        QTest::newRow("h:mm:ss") << QStringLiteral("1:02:03") << 3723 * 1000;
        QTest::newRow("segundos demais") << QStringLiteral("1:75") << -1;
        QTest::newRow("texto") << QStringLiteral("x") << -1;
        // Bug: estourava o int e guardava uma duração minúscula e errada.
        QTest::newRow("enorme") << QStringLiteral("99999999") << -1;
        QTest::newRow("mais de 24 h") << QStringLiteral("25:00:00") << -1;
    }

    void timeParsing()
    {
        QFETCH(QString, text);
        QFETCH(int, ms);
        QCOMPARE(RundownTime::parseDurationMs(text), ms);
    }

    // Bug: ao abrir outro preset, as marcas de no ar/preview do anterior ficavam (os ids de
    // item se repetem entre programações) e o item errado aparecia NO AR.
    void openingAnotherRundownForgetsOldMarks()
    {
        rundown->reset(plain(5));
        rundown->take(2);
        finishTransition(); // no ar: input 2 (item 2)

        Rundown other;
        other.startMinute = 19 * 60 + 30;
        other.items = {{1, 2, 5 * Minute, NoBlock, {}}, {2, 3, 5 * Minute, NoBlock, {}}, {3, 2, 5 * Minute, NoBlock, {}}};
        rundown->reset(other);

        QVERIFY(role(0, RundownModel::OnAirRole).toBool()); // primeiro item com o input no ar
        QVERIFY(!role(1, RundownModel::OnAirRole).toBool());
        QVERIFY(!role(2, RundownModel::OnAirRole).toBool());
    }

    // --- Compacto -----------------------------------------------------------------------

    void compactKeepsItemsNearOnAirFull()
    {
        rundown->reset(plain(5));
        rundown->items()->setFullCapacity(3);
        rundown->take(3);
        finishTransition();
        // No ar: item 3. Inteiros: 3, 4 (depois) e 2 (antes); o resto compacto.
        QList<bool> compact;
        for (int row = 0; row < 5; ++row)
            compact.append(role(row, RundownModel::CompactRole).toBool());
        QCOMPARE(compact, (QList<bool>{true, false, false, false, true}));
        QCOMPARE(role(1, RundownModel::BlockFullCountRole).toInt(), 1); // fora de bloco: só ele
    }

    // --- No ar, preview, próximo ---------------------------------------------------------

    void clickCuesPreviewAndDoubleClickTakesToAir()
    {
        rundown->reset(plain(3));
        rundown->click(2, 0);
        QCOMPARE(switcher->previewId(), 2);
        QVERIFY(role(1, RundownModel::PreviewRole).toBool());
        QVERIFY(role(0, RundownModel::NextRole).toBool()); // nada no ar: o primeiro é o próximo

        rundown->click(3, Qt::ControlModifier); // só seleciona
        QCOMPARE(switcher->previewId(), 2);

        rundown->take(2);
        finishTransition();
        QCOMPARE(switcher->programId(), 2);
        QVERIFY(role(1, RundownModel::OnAirRole).toBool());
        QVERIFY(role(2, RundownModel::NextRole).toBool());

        rundown->takeNext();
        finishTransition();
        QCOMPARE(switcher->programId(), 3);
        QVERIFY(role(2, RundownModel::OnAirRole).toBool());
        QVERIFY(role(1, RundownModel::PreviewRole).toBool()); // o que saiu do ar volta ao preview
    }

    // O mesmo input em dois itens: o item mandado pela programação é o que fica marcado.
    void repeatedInputMarksTheTakenItem()
    {
        Rundown start = plain(3);
        start.items[2].input = 1; // itens 1 e 3 com o input 1
        rundown->reset(start);
        rundown->take(3);
        finishTransition();
        QVERIFY(!role(0, RundownModel::OnAirRole).toBool());
        QVERIFY(role(2, RundownModel::OnAirRole).toBool());
    }

    // --- Avançar sozinho -----------------------------------------------------------------

    void endedMediaAdvancesWithinAutoBlock()
    {
        Rundown start = plain(4);
        start.blocks = {{1, QStringLiteral("Vídeos"), true}};
        start.items[0].block = start.items[1].block = 1;
        rundown->reset(start);

        rundown->take(1);
        finishTransition();
        inputs->setMediaStatus(1, 10 * 1000, 10 * 1000, int(MediaState::Ended));
        finishTransition();
        QCOMPARE(switcher->programId(), 2);

        // Último item do bloco: a programação para.
        inputs->setMediaStatus(2, 10 * 1000, 10 * 1000, int(MediaState::Ended));
        QVERIFY(!switcher->transitioning());
        QCOMPARE(switcher->programId(), 2);
    }

    void endedMediaDoesNothingWhenAutoAdvanceIsOff()
    {
        Rundown start = plain(2);
        start.blocks = {{1, QStringLiteral("Vídeos"), false}};
        start.items[0].block = start.items[1].block = 1;
        rundown->reset(start);
        rundown->take(1);
        finishTransition();
        inputs->setMediaStatus(1, 10 * 1000, 10 * 1000, int(MediaState::Ended));
        QVERIFY(!switcher->transitioning());
        QCOMPARE(switcher->programId(), 1);
    }

    // --- Pedidos de plugin (hinos da fila) -------------------------------------------------

    void addCueFindsOfferByKey()
    {
        QCOMPARE(rundown->cueOffers(3).size(), 2);
        QCOMPARE(rundown->cueOffers(3).at(0).toMap().value(QStringLiteral("key")).toString(), QStringLiteral("hymn:15"));
        QVERIFY(rundown->cueOffers(1).isEmpty());
        QVERIFY(rundown->cueOffers(99).isEmpty());

        rundown->addCue(3, QStringLiteral("hymn:42"));
        rundown->addCue(3, QStringLiteral("hymn:7"));  // a fila mudou com o menu aberto: ignora
        rundown->addCue(99, QStringLiteral("hymn:15")); // input que não existe
        QCOMPARE(rundown->count(), 1);
        const RundownItem &item = rundown->rundown().items.constFirst();
        QCOMPARE(item.input, 3);
        QCOMPARE(item.cue.key, QStringLiteral("hymn:42"));
        QCOMPARE(item.cue.label, QStringLiteral("Hino 42 · Grandioso és tu"));
    }

    void addAllCuesKeepsQueueOrder()
    {
        QSignalSpy changed(rundown, &RundownController::changed);
        rundown->addAllCues(3);
        QCOMPARE(changed.size(), 1); // um commit só
        QCOMPARE(rundown->count(), 2);
        QCOMPARE(rundown->rundown().items.at(0).cue.key, QStringLiteral("hymn:15"));
        QCOMPARE(rundown->rundown().items.at(1).cue.key, QStringLiteral("hymn:42"));
        rundown->addAllCues(1); // sem ofertas: nada
        QCOMPARE(rundown->count(), 2);
    }

    void cueRoleShowsLabel()
    {
        rundown->addInput(3);
        rundown->addCue(3, QStringLiteral("hymn:15"));
        QVERIFY(role(0, RundownModel::CueRole).toString().isEmpty());
        QCOMPARE(role(1, RundownModel::CueRole).toString(), QStringLiteral("Hino 15 · Castelo forte"));
        QCOMPARE(role(1, RundownModel::NameRole).toString(), QStringLiteral("Input 3"));
        QCOMPARE(rundown->items()->roleNames().value(RundownModel::CueRole), QByteArray("cue"));
    }

    void cueRunsBeforeTake()
    {
        rundown->addInput(1);
        rundown->addCue(3, QStringLiteral("hymn:15"));
        rundown->take(1);
        finishTransition();
        QVERIFY(cues->ran.isEmpty()); // item sem pedido: nada roda

        rundown->take(2);
        QCOMPARE(cues->ran.size(), 1);
        QCOMPARE(cues->ran.constFirst(), (QPair<InputId, QString>(3, QStringLiteral("hymn:15"))));
        QCOMPARE(cues->programWhenRan.constFirst(), 1); // rodou antes do corte
        finishTransition();
        QCOMPARE(switcher->programId(), 3);
        QVERIFY(rundown->problem().isEmpty());
    }

    void refusedCueKeepsProgramAndShowsProblem()
    {
        rundown->addInput(1);
        rundown->addCue(3, QStringLiteral("hymn:15"));
        rundown->take(1);
        finishTransition();
        cues->accept = false;
        QSignalSpy problem(rundown, &RundownController::problemChanged);

        rundown->take(2);
        QVERIFY(!switcher->transitioning());
        QCOMPARE(switcher->programId(), 1);
        QCOMPARE(problem.size(), 1);
        QVERIFY(rundown->problem().contains(QStringLiteral("Hino 15 · Castelo forte")));
        QVERIFY(rundown->problem().contains(QStringLiteral("Input 3")));

        rundown->take(2); // mesmo aviso: não avisa de novo
        QCOMPARE(problem.size(), 1);

        cues->accept = true;
        rundown->take(2);
        finishTransition();
        QCOMPARE(switcher->programId(), 3);
        QVERIFY(rundown->problem().isEmpty()); // corte que deu certo limpa o aviso
        QCOMPARE(problem.size(), 2);

        cues->accept = false;
        rundown->take(2);
        rundown->dismissProblem();
        QVERIFY(rundown->problem().isEmpty());
    }

    // O clique manda ao preview sem abrir o hino (o telão por saída externa mudaria sem corte).
    void clickDoesNotRunCue()
    {
        rundown->addCue(3, QStringLiteral("hymn:15"));
        rundown->click(1, 0);
        QCOMPARE(switcher->previewId(), 3);
        QVERIFY(cues->ran.isEmpty());
    }

    void nextTakesItemWithCue()
    {
        rundown->addInput(1);
        rundown->addCue(3, QStringLiteral("hymn:42"));
        rundown->takeNext();
        finishTransition();
        QCOMPARE(switcher->programId(), 1);
        rundown->takeNext();
        finishTransition();
        QCOMPARE(cues->ran.size(), 1);
        QCOMPARE(cues->ran.constFirst().second, QStringLiteral("hymn:42"));
        QCOMPARE(switcher->programId(), 3);
    }

    // Sem quem rode os pedidos (plugin fora): o item com pedido não vai ao ar.
    void cueWithoutPluginsIsRefused()
    {
        rundown->addCue(3, QStringLiteral("hymn:15"));
        rundown->setCues(nullptr);
        QVERIFY(rundown->cueOffers(3).isEmpty());
        rundown->take(1);
        QVERIFY(!switcher->transitioning());
        QVERIFY(!rundown->problem().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestRundownController)
#include "tst_rundowncontroller.moc"
