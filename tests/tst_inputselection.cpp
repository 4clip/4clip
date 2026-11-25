#include "DemoProject.h"
#include "GridReorder.h"
#include "InputFilterModel.h"
#include "InputModel.h"
#include "InputSelection.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;

// Grade de inputs: selecionar vários cartões e calcular a reordenação ao arrastar,
// inclusive numa aba filtrada.
class TestInputSelection : public QObject
{
    Q_OBJECT

private:
    InputModel *inputs = nullptr;
    InputFilterModel *visible = nullptr;
    InputSelection *selection = nullptr;

    QList<InputId> grid() const
    {
        QList<InputId> ids;
        for (const Input &input : inputs->inputs())
            ids.append(input.id);
        return ids;
    }

    // Aplica os passos como a grade faz (InputsController::reorder → InputModel::move).
    void apply(const QVariantList &steps)
    {
        for (const QVariant &step : steps) {
            const QVariantMap map = step.toMap();
            QVERIFY(inputs->move(map.value(QStringLiteral("inputId")).toInt(), map.value(QStringLiteral("position")).toInt()));
        }
    }

    static QList<InputId> applied(QList<InputId> all, const QList<GridMove> &moves)
    {
        for (const GridMove &move : moves)
            all.move(all.indexOf(move.input), move.position);
        return all;
    }

private slots:
    void init()
    {
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs); // ids 1..9 na ordem
        visible = new InputFilterModel(this);
        visible->setSourceModel(inputs);
        selection = new InputSelection(this);
        selection->setInputs(inputs);
        selection->setVisible(visible);
    }

    void cleanup()
    {
        delete selection;
        delete visible;
        delete inputs;
    }

    // Bug: a seleção sobrevivia à troca de preset e cartões do projeto novo (mesmos ids)
    // apareciam selecionados.
    void openingAnotherProjectClearsTheSelection()
    {
        selection->toggle(2);
        selection->toggle(3);
        QCOMPARE(selection->count(), 2);

        inputs->setInputs(makeDemoProject().inputs); // mesmos ids, outro projeto

        QCOMPARE(selection->count(), 0);
    }

    void planMovesOneCardForwardAndBack()
    {
        const QList<InputId> all{1, 2, 3, 4, 5};
        const GridReorder reorder(all, all);
        QCOMPARE(applied(all, reorder.plan({1}, 3)), (QList<InputId>{2, 3, 1, 4, 5}));
        QCOMPARE(applied(all, reorder.plan({5}, 0)), (QList<InputId>{5, 1, 2, 3, 4}));
        QCOMPARE(applied(all, reorder.plan({2}, 5)), (QList<InputId>{1, 3, 4, 5, 2}));
    }

    void planDropOnItselfDoesNothing()
    {
        const QList<InputId> all{1, 2, 3};
        const GridReorder reorder(all, all);
        QVERIFY(reorder.plan({2}, 1).isEmpty());
        QVERIFY(reorder.plan({2}, 2).isEmpty());
    }

    void planKeepsGroupInGridOrder()
    {
        const QList<InputId> all{1, 2, 3, 4, 5, 6};
        const GridReorder reorder(all, all);
        // Ordem em que foram selecionados não importa: vão na ordem da grade.
        QCOMPARE(applied(all, reorder.plan({5, 2}, 0)), (QList<InputId>{2, 5, 1, 3, 4, 6}));
        QCOMPARE(applied(all, reorder.plan({1, 3}, 6)), (QList<InputId>{2, 4, 5, 6, 1, 3}));
        QCOMPARE(applied(all, reorder.plan({1, 6}, 3)), (QList<InputId>{2, 3, 1, 6, 4, 5}));
    }

    void planInFilteredTabUsesVisibleNeighbour()
    {
        // Aba com 2, 5 e 8: soltar o 8 antes do 5 o põe logo antes do 5 na grade completa;
        // os escondidos (3, 4, 6, 7) não saem do lugar.
        const QList<InputId> all{1, 2, 3, 4, 5, 6, 7, 8, 9};
        const GridReorder reorder(all, {2, 5, 8});
        QCOMPARE(applied(all, reorder.plan({8}, 1)), (QList<InputId>{1, 2, 3, 4, 8, 5, 6, 7, 9}));
        // Depois do último visível: logo depois do 8, não no fim da grade.
        QCOMPARE(applied(all, reorder.plan({2}, 3)), (QList<InputId>{1, 3, 4, 5, 6, 7, 8, 2, 9}));
    }

    void planIgnoresUnknownIdsAndBadIndex()
    {
        const QList<InputId> all{1, 2, 3};
        const GridReorder reorder(all, {1, 2, 3, 42});
        QVERIFY(reorder.plan({42}, 0).isEmpty());
        QCOMPARE(applied(all, reorder.plan({3}, -5)), (QList<InputId>{3, 1, 2}));
        QCOMPARE(applied(all, reorder.plan({1}, 99)), (QList<InputId>{2, 3, 1}));
        // Tudo selecionado: não há vizinho para servir de referência.
        QVERIFY(reorder.plan({1, 2, 3}, 1).isEmpty());
    }

    void toggleAddsAndRemoves()
    {
        QSignalSpy changed(selection, &InputSelection::changed);
        selection->toggle(3);
        selection->toggle(7);
        QCOMPARE(selection->ids(), (QList<int>{3, 7}));
        selection->toggle(3);
        QCOMPARE(selection->ids(), (QList<int>{7}));
        QCOMPARE(changed.count(), 3);
        selection->toggle(42); // id desconhecido
        QCOMPARE(selection->count(), 1);
    }

    void extendSelectsRangeFromAnchor()
    {
        selection->setAnchor(6);
        selection->extendTo(3);
        QCOMPARE(selection->ids(), (QList<int>{3, 4, 5, 6}));
        // A âncora fica: novo Shift-clique refaz a faixa a partir dela.
        selection->extendTo(8);
        QCOMPARE(selection->ids(), (QList<int>{6, 7, 8}));
    }

    void extendWithoutAnchorSelectsOnlyThatCard()
    {
        selection->extendTo(4);
        QCOMPARE(selection->ids(), (QList<int>{4}));
    }

    void setAnchorAndClearEmptySelection()
    {
        selection->toggle(2);
        selection->setAnchor(5);
        QCOMPARE(selection->count(), 0);
        selection->toggle(2);
        selection->clear();
        QCOMPARE(selection->count(), 0);
    }

    void hiddenCardsLeaveSelection()
    {
        selection->toggle(1);
        selection->toggle(4);
        visible->setGroup(QStringLiteral("louvor")); // 3, 4, 6, 9
        QCOMPARE(selection->ids(), (QList<int>{4}));
        inputs->remove(4);
        QCOMPARE(selection->count(), 0);
    }

    void draggedIsSelectionOnlyWhenCardIsSelected()
    {
        selection->toggle(7);
        selection->toggle(2);
        QCOMPARE(selection->dragged(7), (QList<int>{2, 7}));
        QCOMPARE(selection->dragged(5), (QList<int>{5}));
        QVERIFY(selection->dragged(42).isEmpty());
    }

    void reorderStepsMoveInputsInFilteredTab()
    {
        visible->setGroup(QStringLiteral("avisos")); // 7, 8, 9
        apply(selection->reorderSteps({9}, 0));
        QCOMPARE(grid(), (QList<InputId>{1, 2, 3, 4, 5, 6, 9, 7, 8}));
    }

    void reorderStepsMoveGroupInAllTab()
    {
        apply(selection->reorderSteps({2, 4}, 9));
        QCOMPARE(grid(), (QList<InputId>{1, 3, 5, 6, 7, 8, 9, 2, 4}));
    }
};

QTEST_GUILESS_MAIN(TestInputSelection)
#include "tst_inputselection.moc"
