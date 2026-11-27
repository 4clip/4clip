#include "ExternalOutputController.h"
#include "ExternalOutputModel.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "ProgramScreenOutput.h"
#include "ScreenList.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

const ScreenInfo Laptop{QStringLiteral("Built-in"), QStringLiteral("Tela do MacBook"), 3024, 1964, 120, true};
const ScreenInfo Projector{QStringLiteral("EPSON#123"), QStringLiteral("EPSON"), 1920, 1080, 60, false};

// Monitores de mentira: o teste liga e desliga quando quer.
class FakeScreens final : public ScreenList
{
public:
    QList<ScreenInfo> screens() const override { return list; }
    void set(const QList<ScreenInfo> &screens)
    {
        list = screens;
        emit changed();
    }
    QList<ScreenInfo> list{Laptop, Projector};
};

constexpr InputId Pulpit = 4;
constexpr InputId Slides = 8;

Input input(InputId id, const QString &name)
{
    Input result;
    result.id = id;
    result.name = name;
    return result;
}

} // namespace

class TestExternalOutputController : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    FakeScreens *screens = nullptr;
    InputModel *inputs = nullptr;
    ExternalOutputController *outputs = nullptr;

    QVariant role(int row, int role) const { return outputs->outputs()->data(outputs->outputs()->index(row), role); }
    QString status(int row) const { return role(row, ExternalOutputModel::StatusRole).toString(); }
    QVariantMap destination(const QString &id) const
    {
        for (const QVariant &choice : outputs->destinations()) {
            if (choice.toMap().value(QStringLiteral("id")).toString() == id)
                return choice.toMap();
        }
        return {};
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        screens = new FakeScreens;
        inputs = new InputModel(this);
        inputs->setInputs({input(Pulpit, QStringLiteral("Câmera Púlpito")), input(Slides, QStringLiteral("Slides"))});
        outputs = new ExternalOutputController(engine, screens, inputs, QStringLiteral("ESTUDIO"), this);
    }

    void cleanup()
    {
        delete outputs;
        delete inputs;
        delete screens;
        delete engine;
    }

    void startsWithFourOutputsOff()
    {
        QCOMPARE(outputs->outputs()->rowCount(), ExternalOutputCount);
        for (int i = 0; i < ExternalOutputCount; ++i)
            QCOMPARE(status(i), QStringLiteral("off"));
        QVERIFY(engine->engineOutputStarts.isEmpty());
    }

    void programGoesFullscreenOnTheSecondScreen()
    {
        outputs->setActive(0, true);
        QCOMPARE(status(0), QStringLiteral("fullscreen"));
        QCOMPARE(role(0, ExternalOutputModel::ScreenIndexRole).toInt(), 1);
        QCOMPARE(role(0, ExternalOutputModel::ScreenNameRole).toString(), QStringLiteral("EPSON"));
        QVERIFY(role(0, ExternalOutputModel::ShowsWindowRole).toBool());
    }

    void unpluggingTheChosenScreenClosesTheOutputUntilItReturns()
    {
        outputs->setDestination(0, QStringLiteral("screen:EPSON#123"));
        outputs->setActive(0, true);
        screens->set({Laptop});
        QCOMPARE(status(0), QStringLiteral("disconnected"));
        QVERIFY(!role(0, ExternalOutputModel::ShowsWindowRole).toBool());

        screens->set({Laptop, Projector});
        QCOMPARE(status(0), QStringLiteral("fullscreen"));
    }

    void unpluggedScreenStaysInTheDestinationList()
    {
        outputs->setDestination(0, QStringLiteral("screen:EPSON#123"));
        screens->set({Laptop});
        const QVariantList destinations = outputs->destinations();
        const auto it = std::find_if(destinations.cbegin(), destinations.cend(), [](const QVariant &choice) {
            return choice.toMap().value(QStringLiteral("id")) == QStringLiteral("screen:EPSON#123");
        });
        QVERIFY(it != destinations.cend());
        QCOMPARE(it->toMap().value(QStringLiteral("connected")).toBool(), false);
    }

    void cannotChooseAScreenThatIsNotThere()
    {
        outputs->setDestination(0, QStringLiteral("screen:EPSON#123"));
        screens->set({Laptop});
        QSignalSpy changed(outputs->outputs(), &QAbstractItemModel::dataChanged);
        outputs->setDestination(1, QStringLiteral("screen:EPSON#123"));
        QCOMPARE(role(1, ExternalOutputModel::DestinationKeyRole).toString(), QStringLiteral("window"));
        QCOMPARE(changed.count(), 0);
    }

    void secondOutputOnTheSameScreenWaits()
    {
        outputs->setDestination(0, QStringLiteral("screen:EPSON#123"));
        outputs->setDestination(1, QStringLiteral("screen:EPSON#123"));
        outputs->setActive(0, true);
        outputs->setActive(1, true);
        QCOMPARE(status(1), QStringLiteral("inUse"));
        QCOMPARE(role(1, ExternalOutputModel::ConflictWithRole).toInt(), 1);

        outputs->setActive(0, false);
        QCOMPARE(status(1), QStringLiteral("fullscreen"));
    }

    void ndiOutputGoesToTheEngine()
    {
        outputs->setActive(2, true);
        QCOMPARE(engine->engineOutputStarts.size(), 1);
        const auto [slot, request] = engine->engineOutputStarts.constFirst();
        QCOMPARE(slot, 2);
        QCOMPARE(request.kind, EngineOutputKind::Ndi);
        QCOMPARE(request.source.kind, DisplayTarget::Kind::Program);
        QCOMPARE(request.name, QStringLiteral("4clip 3")); // o NDI acrescenta o computador
        QCOMPARE(status(2), QStringLiteral("live"));
        QCOMPARE(role(2, ExternalOutputModel::NetworkNameRole).toString(), QStringLiteral("ESTUDIO (4clip 3)"));
        QCOMPARE(role(2, ExternalOutputModel::ReasonKeyRole).toString(), QString());
    }

    void ndiWithoutRuntimeSaysToInstallIt()
    {
        engine->ndi = RuntimeState::Missing;
        QCOMPARE(destination(QStringLiteral("ndi")).value(QStringLiteral("available")).toBool(), false);
        QCOMPARE(destination(QStringLiteral("ndi")).value(QStringLiteral("reason")).toString(),
                 QStringLiteral("ndiMissing"));

        outputs->setActive(2, true); // a Saída 3 já vem em NDI
        QCOMPARE(status(2), QStringLiteral("unavailable"));
        QCOMPARE(role(2, ExternalOutputModel::ReasonKeyRole).toString(), QStringLiteral("ndiMissing"));
        QVERIFY(engine->engineOutputStarts.isEmpty());
    }

    void ndiTooOldSaysToUpdateIt()
    {
        engine->ndi = RuntimeState::Incomplete;
        QCOMPARE(destination(QStringLiteral("ndi")).value(QStringLiteral("reason")).toString(),
                 QStringLiteral("ndiIncomplete"));
        outputs->setActive(2, true);
        QCOMPARE(role(2, ExternalOutputModel::ReasonKeyRole).toString(), QStringLiteral("ndiIncomplete"));
    }

    void ndiReadyButEngineWithoutTheOutputIsJustUnavailable()
    {
        engine->unsupportedOutputs = {EngineOutputKind::Ndi};
        QCOMPARE(destination(QStringLiteral("ndi")).value(QStringLiteral("reason")).toString(),
                 QStringLiteral("engine"));
        outputs->setActive(2, true);
        QCOMPARE(role(2, ExternalOutputModel::ReasonKeyRole).toString(), QStringLiteral("engine"));
    }

    void availableDestinationsHaveNoReason()
    {
        for (const QVariant &choice : outputs->destinations())
            QCOMPARE(choice.toMap().value(QStringLiteral("reason")).toString(), QString());
    }

    // Preset salvo num computador com NDI, aberto num sem: a saída ligada não vai ao motor e a
    // linha diz o motivo.
    void presetWithNdiOnAComputerWithoutItExplainsAndSendsNothing()
    {
        engine->ndi = RuntimeState::Missing;
        ExternalOutputs saved = OutputSettings::defaultOutputs();
        saved[2].active = true;
        outputs->reset(saved);
        QCOMPARE(status(2), QStringLiteral("unavailable"));
        QCOMPARE(role(2, ExternalOutputModel::ReasonKeyRole).toString(), QStringLiteral("ndiMissing"));
        QVERIFY(engine->engineOutputStarts.isEmpty());
    }

    void reasonClearsWhenTheOutputIsNoLongerUnavailable()
    {
        engine->ndi = RuntimeState::Missing;
        outputs->setActive(2, true);
        outputs->setDestination(2, QStringLiteral("window"));
        QCOMPARE(status(2), QStringLiteral("window"));
        QCOMPARE(role(2, ExternalOutputModel::ReasonKeyRole).toString(), QString());
    }

    void changingTheSourceOfALiveOutputRestartsItWithTheNewSource()
    {
        outputs->setActive(2, true);
        outputs->setSource(2, QStringLiteral("input:%1").arg(Slides));
        QCOMPARE(engine->engineOutputStarts.size(), 2);
        QCOMPARE(engine->engineOutputStarts.last().second.source.kind, DisplayTarget::Kind::Input);
        QCOMPARE(engine->engineOutputStarts.last().second.source.input, Slides);
    }

    void turningOffStopsTheEngineOutput()
    {
        outputs->setActive(2, true);
        outputs->setActive(2, false);
        QCOMPARE(engine->engineOutputStops, QList<int>{2});
        QCOMPARE(status(2), QStringLiteral("off"));
    }

    void refusedEngineOutputShowsFailure()
    {
        engine->acceptOutputs = false;
        outputs->setActive(2, true);
        QCOMPARE(status(2), QStringLiteral("starting"));
        emit engine->engineOutputStateChanged(2, false);
        QCOMPARE(status(2), QStringLiteral("failed"));
    }

    void destinationTheEngineCannotDoIsUnavailable()
    {
        engine->unsupportedOutputs = {EngineOutputKind::Ndi, EngineOutputKind::Sdi};
        outputs->setDestination(1, QStringLiteral("sdi"));
        QCOMPARE(role(1, ExternalOutputModel::DestinationKeyRole).toString(), QStringLiteral("window"));

        outputs->setActive(2, true); // a Saída 3 já vem em NDI
        QCOMPARE(status(2), QStringLiteral("unavailable"));
        QVERIFY(engine->engineOutputStarts.isEmpty());
    }

    void multiviewCannotGoToTheEngine()
    {
        outputs->setSource(2, QStringLiteral("multiview"));
        outputs->setActive(2, true);
        QCOMPARE(status(2), QStringLiteral("unavailable"));
        QVERIFY(engine->engineOutputStarts.isEmpty());
    }

    void invalidCommandsAreIgnored()
    {
        QSignalSpy changed(outputs->outputs(), &QAbstractItemModel::dataChanged);
        outputs->setActive(-1, true);
        outputs->setActive(ExternalOutputCount, true);
        outputs->setSource(0, QStringLiteral("bogus"));
        outputs->setSource(0, QStringLiteral("input:999"));
        outputs->setDestination(0, QStringLiteral("hdmi"));
        QCOMPARE(changed.count(), 0);
    }

    void deletedInputLeavesTheOutputBlack()
    {
        outputs->setSource(1, QStringLiteral("input:%1").arg(Pulpit));
        inputs->remove(Pulpit);
        QCOMPARE(role(1, ExternalOutputModel::SourceKeyRole).toString(), QStringLiteral("none"));
    }

    // O NDI não pode passar a mandar o program quando o input que ele mostrava some.
    void deletedInputStopsTheEngineOutputInsteadOfSendingTheProgram()
    {
        outputs->setSource(2, QStringLiteral("input:%1").arg(Pulpit));
        outputs->setActive(2, true);
        QCOMPARE(engine->engineOutputStarts.size(), 1);
        inputs->remove(Pulpit);
        QCOMPARE(engine->engineOutputStarts.size(), 1);
        QCOMPARE(engine->engineOutputStops, QList<int>{2});
        QCOMPARE(status(2), QStringLiteral("unavailable"));
    }

    void blackScreenSourceSendsNothingToTheEngine()
    {
        outputs->setSource(3, QStringLiteral("none"));
        outputs->setActive(3, true);
        QVERIFY(engine->engineOutputStarts.isEmpty());
        QCOMPARE(status(3), QStringLiteral("unavailable"));
    }

    void presetWithAMissingInputLeavesTheOutputBlack()
    {
        ExternalOutputs preset = OutputSettings::defaultOutputs();
        preset[2].source = OutputSource::ofInput(12);
        preset[2].active = true;
        outputs->reset(preset);
        QCOMPARE(outputs->settings()[2].source, OutputSource::none());
        QVERIFY(engine->engineOutputStarts.isEmpty());
    }

    void reloadedInputsWithoutTheChosenOneLeaveTheOutputBlack()
    {
        outputs->setSource(1, QStringLiteral("input:%1").arg(Slides));
        inputs->setInputs({input(Pulpit, QStringLiteral("Câmera Púlpito"))});
        QCOMPARE(outputs->settings()[1].source, OutputSource::none());
    }

    void footerSwitchControlsTheFirstProgramScreenOutput()
    {
        QSignalSpy changed(outputs, &ExternalOutputController::screenOutputActiveChanged);
        outputs->setScreenOutputActive(true);
        QVERIFY(outputs->settings()[0].active);
        QCOMPARE(changed.count(), 1);
        outputs->setActive(0, true);
        QCOMPARE(changed.count(), 1);
        QVERIFY(outputs->screenOutputShowing());
        QCOMPARE(outputs->screenOutputStatus(), QStringLiteral("fullscreen"));
        QCOMPARE(outputs->screenOutputScreen(), 2);
    }

    // Saída 1 em NDI: o rodapé não liga o NDI; ajusta a primeira saída livre de janela para o telão.
    void footerSwitchNeverStartsAnEngineOutput()
    {
        outputs->setDestination(0, QStringLiteral("ndi"));
        QVERIFY(!outputs->screenOutputActive());
        outputs->setScreenOutputActive(true);
        QVERIFY(engine->engineOutputStarts.isEmpty());
        QVERIFY(!outputs->settings()[0].active);
        const ExternalOutput &screen = outputs->settings()[1];
        QCOMPARE(screen.source, OutputSource::program());
        QCOMPARE(screen.destination.kind, OutputDestination::Kind::AutoScreen);
        QVERIFY(screen.active);
        QVERIFY(outputs->screenOutputActive());
        QCOMPARE(status(1), QStringLiteral("fullscreen"));
    }

    // Menu do botão Tela cheia: escolher o monitor (ou a janela) liga a saída do botão nele.
    void footerMenuSendsTheProgramToTheChosenScreen()
    {
        const QString laptop = OutputDestination{OutputDestination::Kind::Screen, Laptop.id}.key();
        outputs->showScreenOutputOn(laptop);
        QVERIFY(outputs->screenOutputActive());
        QCOMPARE(outputs->screenOutputDestination(), laptop);
        QCOMPARE(outputs->screenOutputScreen(), 1);

        QSignalSpy state(outputs, &ExternalOutputController::screenOutputStateChanged);
        outputs->showScreenOutputOn(QStringLiteral("window"));
        QCOMPARE(outputs->screenOutputDestination(), QStringLiteral("window"));
        QVERIFY(state.count() >= 1);
        outputs->showScreenOutputOn(QStringLiteral("auto"));
        QCOMPARE(outputs->screenOutputScreen(), 2);
        QCOMPARE(ProgramScreenOutput::find(outputs->settings()), 0); // a mesma saída, sem criar outra
    }

    void footerMenuIgnoresMissingScreensAndEngineDestinations()
    {
        outputs->showScreenOutputOn(QStringLiteral("screen:Desligado#9"));
        outputs->showScreenOutputOn(QStringLiteral("ndi"));
        outputs->showScreenOutputOn(QStringLiteral("qualquer"));
        QVERIFY(!outputs->screenOutputActive());
        QVERIFY(outputs->screenOutputDestination().isEmpty() || !outputs->settings()[0].active);
        QVERIFY(engine->engineOutputStarts.isEmpty());
    }

    void footerSwitchIgnoresAMultiviewOnTheScreen()
    {
        outputs->setSource(0, QStringLiteral("multiview"));
        outputs->setActive(0, true);
        QVERIFY(!outputs->screenOutputActive());
        outputs->setScreenOutputActive(true);
        QCOMPARE(outputs->settings()[0].source, OutputSource::multiview());
        QCOMPARE(outputs->settings()[1].source, OutputSource::program());
        QVERIFY(outputs->settings()[1].active);
    }

    void turningOnAnNdiProgramDoesNotLightTheFooter()
    {
        outputs->setDestination(0, QStringLiteral("ndi"));
        outputs->setActive(0, true);
        QVERIFY(!outputs->screenOutputActive());
    }

    void footerSwitchDoesNothingWhenAllOutputsAreBusy()
    {
        outputs->setDestination(0, QStringLiteral("ndi"));
        for (int i = 0; i < ExternalOutputCount; ++i)
            outputs->setActive(i, true);
        const ExternalOutputs before = outputs->settings();
        outputs->setScreenOutputActive(true);
        QCOMPARE(outputs->settings(), before);
        QVERIFY(!outputs->screenOutputActive());
    }

    // Monitor escolhido desligado: o pedido continua, mas nada está na tela.
    void footerShowsWhatIsReallyOnTheScreen()
    {
        outputs->setDestination(0, QStringLiteral("screen:EPSON#123"));
        outputs->setScreenOutputActive(true);
        QSignalSpy state(outputs, &ExternalOutputController::screenOutputStateChanged);
        screens->set({Laptop});
        QVERIFY(outputs->screenOutputActive());
        QVERIFY(!outputs->screenOutputShowing());
        QCOMPARE(outputs->screenOutputStatus(), QStringLiteral("disconnected"));
        QCOMPARE(outputs->screenOutputScreen(), 0);
        QCOMPARE(state.count(), 1);
    }

    void togglingNotifiesOnlyTheRolesThatChanged()
    {
        QSignalSpy changed(outputs->outputs(), &QAbstractItemModel::dataChanged);
        outputs->setActive(0, true);
        QCOMPARE(changed.count(), 1);
        const auto roles = changed.constFirst().at(2).value<QList<int>>();
        QVERIFY(roles.contains(ExternalOutputModel::ActiveRole));
        QVERIFY(roles.contains(ExternalOutputModel::StatusRole));
        QVERIFY(!roles.contains(ExternalOutputModel::SourceKeyRole));
    }

    void restoreDefaultsTurnsEverythingOff()
    {
        outputs->setActive(2, true);
        outputs->setSource(0, QStringLiteral("preview"));
        outputs->restoreDefaults();
        QCOMPARE(outputs->settings(), OutputSettings::defaultOutputs());
        QCOMPARE(engine->engineOutputStops, QList<int>{2});
    }

    void sourcesListInputsWithTheirNumber()
    {
        const QVariantList sources = outputs->sources();
        QCOMPARE(sources.at(0).toMap().value(QStringLiteral("id")).toString(), QStringLiteral("program"));
        const QVariantMap slides = sources.at(4).toMap();
        QCOMPARE(slides.value(QStringLiteral("id")).toString(), QStringLiteral("input:%1").arg(Slides));
        QCOMPARE(slides.value(QStringLiteral("number")).toInt(), 2);
    }
};

QTEST_GUILESS_MAIN(TestExternalOutputController)
#include "tst_externaloutputcontroller.moc"
