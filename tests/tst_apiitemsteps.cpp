#include "ApiTestRig.h"

#include "PluginInput.h"
#include "FourclipPlugin.h"

#include <QTest>

using namespace fourclip;
using namespace fourclip::test;

namespace {

const QString PluginId = QStringLiteral("io.fourclip.placar");
const QString ScoreType = QStringLiteral("placar");
const QString PlainType = QStringLiteral("aviso"); // sem próxima/anterior
const QString NextAction = QStringLiteral("io.fourclip.placar.next");
const QString PreviousAction = QStringLiteral("io.fourclip.placar.previous");
constexpr InputId ScoreInput = 60;
constexpr InputId PlainInput = 61;
constexpr InputId DemoList = 7; // a Lista do preset de demonstração (tst_apifunctions)

// Plugin com um tipo que declara próxima/anterior (como o Hinário) e outro sem.
class StepStub final : public plugin::FourclipPlugin
{
public:
    plugin::Manifest manifest() const override
    {
        plugin::Manifest manifest;
        manifest.id = PluginId;
        manifest.name = QStringLiteral("Placar");
        manifest.version = QStringLiteral("1.0");
        return manifest;
    }
    void activate(plugin::PluginHost &host) override
    {
        host.registerAction({NextAction, QStringLiteral("Placar › Próximo"), QStringLiteral("next")});
        host.registerAction({PreviousAction, QStringLiteral("Placar › Anterior"), QStringLiteral("previous")});
        plugin::InputType score;
        score.typeId = ScoreType;
        score.name = QStringLiteral("Placar");
        score.nextAction = NextAction;
        score.previousAction = PreviousAction;
        host.registerInputType(score);
        plugin::InputType plain;
        plain.typeId = PlainType;
        plain.name = QStringLiteral("Aviso");
        host.registerInputType(plain);
    }
    void deactivate() override {}
    bool runAction(const QString &actionId, InputId input) override
    {
        calls.append({actionId, input});
        return true;
    }

    QList<QPair<QString, InputId>> calls;
};

} // namespace

// NextItem/PreviousItem pela API seguem as setas → / ← (ItemStep): input de plugin com
// próxima/anterior recebe a ação do plugin; Lista e Slides continuam no MediaController.
class TestApiItemSteps : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<ApiTestRig> rig;
    StepStub *stub = nullptr;

    ApiResult run(const QString &name, const ApiParams &params = {})
    {
        return rig->functions->execute(name, params, allApiPermissions());
    }

    void addPluginInput(InputId id, const QString &type)
    {
        Input input;
        input.id = id;
        input.name = QStringLiteral("Placar %1").arg(id);
        input.kind = InputKind::Plugin;
        input.settings = PluginInput::settingsFor(PluginId, type);
        QList<Input> all = rig->inputs->inputs();
        all.append(input);
        rig->inputs->setInputs(all);
    }

private slots:
    void init()
    {
        rig = std::make_unique<ApiTestRig>();
        auto owned = std::make_unique<StepStub>();
        stub = owned.get();
        rig->plugins->add(std::move(owned));
        rig->plugins->activate(PluginId);
        addPluginInput(ScoreInput, ScoreType);
        addPluginInput(PlainInput, PlainType);
    }
    void cleanup() { rig.reset(); }

    void pluginInputOnProgramRunsThePluginStep()
    {
        rig->switcher->reset(ScoreInput, NoInput);
        QVERIFY(run(QStringLiteral("NextItem")).ok);
        QVERIFY(run(QStringLiteral("PreviousItem")).ok);
        QCOMPARE(stub->calls.size(), 2);
        QCOMPARE(stub->calls.at(0), qMakePair(NextAction, ScoreInput));
        QCOMPARE(stub->calls.at(1), qMakePair(PreviousAction, ScoreInput));
        QVERIFY(rig->engine->sequenceSteps.isEmpty());
    }

    void inputParameterChoosesThePluginInput()
    {
        QVERIFY(run(QStringLiteral("NextItem"), {{QStringLiteral("input"), QStringLiteral("id:60")}}).ok);
        QCOMPARE(stub->calls.size(), 1);
        QCOMPARE(stub->calls.constFirst(), qMakePair(NextAction, ScoreInput));
    }

    // Tipo sem próxima/anterior: nada vai ao plugin (e a mídia não tem o que fazer com ele).
    void pluginTypeWithoutStepsIsLeftAlone()
    {
        QVERIFY(run(QStringLiteral("NextItem"), {{QStringLiteral("input"), QStringLiteral("id:61")}}).ok);
        QVERIFY(stub->calls.isEmpty());
        QVERIFY(rig->engine->sequenceSteps.isEmpty());
    }

    void listsStillStepThroughTheMedia()
    {
        QVERIFY(run(QStringLiteral("NextItem"), {{QStringLiteral("input"), QString::number(DemoList)}}).ok);
        QVERIFY(stub->calls.isEmpty());
        QCOMPARE(rig->engine->sequenceSteps.constLast(), qMakePair(DemoList, +1));
    }

    // Plugin desativado: o input dele vira um input comum para as setas (nada acontece).
    void inactivePluginIsNotCalled()
    {
        rig->plugins->deactivate(PluginId);
        rig->switcher->reset(ScoreInput, NoInput);
        QVERIFY(run(QStringLiteral("NextItem")).ok);
        QVERIFY(stub->calls.isEmpty());
    }

    void noProgramIsAnError()
    {
        rig->switcher->reset(NoInput, NoInput);
        const ApiResult result = run(QStringLiteral("NextItem"));
        QVERIFY(!result.ok);
        QCOMPARE(result.error, QStringLiteral("Nenhum input no ar."));
    }

    void unknownInputIsAnError()
    {
        QVERIFY(!run(QStringLiteral("NextItem"), {{QStringLiteral("input"), QStringLiteral("id:99")}}).ok);
        QVERIFY(stub->calls.isEmpty());
    }
};

QTEST_MAIN(TestApiItemSteps)
#include "tst_apiitemsteps.moc"
