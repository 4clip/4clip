#include "FakeEngine.h"
#include "InputModel.h"
#include "OverlayController.h"
#include "RundownController.h"
#include "RundownCues.h"
#include "RundownModel.h"
#include "SwitcherController.h"

#include <QHash>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace fourclip;
using fourclip::test::FakeEngine;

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

// Programação: itens com pedido de plugin (hinos da fila), que roda só ao levar ao ar.
class TestRundownCueItems : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    RundownController *rundown = nullptr;
    std::unique_ptr<FakeRundownCues> cues;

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
        overlays = new OverlayController(engine, inputs, this);
        rundown = new RundownController(inputs, switcher, overlays, this);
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
        delete overlays;
        cues.reset();
        delete switcher;
        delete inputs;
        delete engine;
    }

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

    // Trocar o idioma com o aviso aberto: o QML relê o texto (traduzido na leitura).
    void problemFollowsTheLanguage()
    {
        rundown->addCue(3, QStringLiteral("hymn:15"));
        cues->accept = false;
        rundown->take(1);
        QSignalSpy problem(rundown, &RundownController::problemChanged);
        rundown->retranslate();
        QCOMPARE(problem.size(), 1);
        rundown->dismissProblem();
        rundown->retranslate(); // sem aviso: nada a reler
        QCOMPARE(problem.size(), 2);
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

    // "Todos os hinos": vários itens no mesmo input. Com o primeiro no ar, o segundo só troca o
    // hino (o pedido roda), sem transição do input para ele mesmo e sem perder o preview montado.
    void nextItemOnTheSameInputOnlyRunsTheCue()
    {
        rundown->addAllCues(3);
        rundown->takeNext();
        finishTransition();
        QCOMPARE(switcher->programId(), 3);
        switcher->selectPreview(1); // a câmera, montada para depois do hino

        rundown->takeNext();
        QCOMPARE(cues->ran.size(), 2);
        QCOMPARE(cues->ran.at(1).second, QStringLiteral("hymn:42"));
        QVERIFY(!switcher->transitioning());
        QCOMPARE(switcher->programId(), 3);
        QCOMPARE(switcher->previewId(), 1);
        QVERIFY(!role(0, RundownModel::OnAirRole).toBool());
        QVERIFY(role(1, RundownModel::OnAirRole).toBool());
        QVERIFY(rundown->problem().isEmpty());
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

QTEST_GUILESS_MAIN(TestRundownCueItems)
#include "tst_rundowncueitems.moc"
