#include "OutputRouting.h"
#include "ProjectSerializer.h"

#include <QTest>

using namespace fourclip;

namespace {

using Kind = OutputDestination::Kind;
using State = OutputPlacement::State;

const ScreenInfo Laptop{QStringLiteral("Built-in"), QStringLiteral("Tela do MacBook"), 3024, 1964, 120, true};
const ScreenInfo Projector{QStringLiteral("EPSON#123"), QStringLiteral("EPSON"), 1920, 1080, 60, false};
const ScreenInfo Booth{QStringLiteral("DELL#9"), QStringLiteral("DELL"), 1920, 1080, 60, false};

ExternalOutput on(OutputSource source, OutputDestination destination)
{
    return {source, destination, true};
}

ExternalOutputs onlyFirst(const ExternalOutput &output)
{
    ExternalOutputs outputs{};
    outputs[0] = output;
    return outputs;
}

bool everything(Kind)
{
    return true;
}

} // namespace

class TestOutputRouting : public QObject
{
    Q_OBJECT

private slots:
    void inactiveOutputsStayOff()
    {
        const OutputPlacements placed =
            OutputRouting::place(OutputSettings::defaultOutputs(), {Laptop, Projector}, everything);
        for (const OutputPlacement &placement : placed)
            QCOMPARE(placement.state, State::Off);
    }

    void autoScreenPicksFirstScreenThatIsNotTheOperators()
    {
        const auto placed = OutputRouting::place(onlyFirst(on(OutputSource::program(), {Kind::AutoScreen, {}})),
                                                 {Laptop, Projector}, everything);
        QCOMPARE(placed[0].state, State::Fullscreen);
        QCOMPARE(placed[0].screen, 1);
    }

    // Com um monitor só, o telão vira janela para não cobrir a tela do operador.
    void autoScreenWithoutSecondScreenOpensAWindow()
    {
        const auto placed =
            OutputRouting::place(onlyFirst(on(OutputSource::program(), {Kind::AutoScreen, {}})), {Laptop}, everything);
        QCOMPARE(placed[0].state, State::Windowed);
        QCOMPARE(placed[0].screen, 0);
        QVERIFY(placed[0].noSecondScreen);
    }

    void chosenScreenThatIsUnpluggedIsDisconnected()
    {
        const auto placed = OutputRouting::place(onlyFirst(on(OutputSource::program(), {Kind::Screen, Booth.id})),
                                                 {Laptop, Projector}, everything);
        QCOMPARE(placed[0].state, State::Disconnected);
        QCOMPARE(placed[0].screen, -1);
    }

    void lowerNumberedOutputKeepsTheScreen()
    {
        ExternalOutputs outputs{};
        outputs[0] = on(OutputSource::program(), {Kind::Screen, Projector.id});
        outputs[2] = on(OutputSource::multiview(), {Kind::Screen, Projector.id});
        const auto placed = OutputRouting::place(outputs, {Laptop, Projector}, everything);
        QCOMPARE(placed[0].state, State::Fullscreen);
        QCOMPARE(placed[2].state, State::ScreenInUse);
        QCOMPARE(placed[2].conflictWith, 1);
    }

    // Quem escolheu o monitor pelo nome fica com ele; o automático pega o que sobrou.
    void namedScreenWinsOverAutoScreen()
    {
        ExternalOutputs outputs{};
        outputs[0] = on(OutputSource::program(), {Kind::AutoScreen, {}});
        outputs[1] = on(OutputSource::multiview(), {Kind::Screen, Projector.id});
        const auto placed = OutputRouting::place(outputs, {Laptop, Projector, Booth}, everything);
        QCOMPARE(placed[1].screen, 1);
        QCOMPARE(placed[0].state, State::Fullscreen);
        QCOMPARE(placed[0].screen, 2);
    }

    void engineDestinationsDependOnTheEngine()
    {
        ExternalOutputs outputs{};
        outputs[0] = on(OutputSource::program(), {Kind::Ndi, {}});
        outputs[1] = on(OutputSource::program(), {Kind::Sdi, {}});
        outputs[2] = on(OutputSource::multiview(), {Kind::Ndi, {}});
        const auto placed = OutputRouting::place(outputs, {Laptop}, [](Kind kind) { return kind == Kind::Ndi; });
        QCOMPARE(placed[0].state, State::Engine);
        QCOMPARE(placed[1].state, State::Unavailable);
        QCOMPARE(placed[2].state, State::Unavailable); // o motor não compõe o multiview
    }

    // Tela preta e multiview não existem no motor: nada vai para ele (nunca o program).
    void engineDestinationWithoutAnEngineSourceIsUnavailable()
    {
        for (const OutputSource &source : {OutputSource::none(), OutputSource::multiview()}) {
            const auto placed = OutputRouting::place(onlyFirst(on(source, {Kind::Ndi, {}})), {Laptop}, everything);
            QCOMPARE(placed[0].state, State::Unavailable);
        }
    }

    void keysRoundTrip()
    {
        for (const OutputSource &source : {OutputSource::program(), OutputSource::preview(), OutputSource::multiview(),
                                           OutputSource::none(), OutputSource::ofInput(0), OutputSource::ofInput(12)})
            QCOMPARE(OutputSource::fromKey(source.key()), source);
        for (const OutputDestination &destination :
             {OutputDestination{Kind::AutoScreen, {}}, OutputDestination{Kind::Screen, Projector.id},
              OutputDestination{Kind::Window, {}}, OutputDestination{Kind::Ndi, {}}, OutputDestination{Kind::Sdi, {}},
              OutputDestination{Kind::VirtualCamera, {}}})
            QCOMPARE(OutputDestination::fromKey(destination.key()), destination);
    }

    void invalidKeysAreRejected()
    {
        bool ok = true;
        OutputSource::fromKey(QStringLiteral("input:abc"), &ok);
        QVERIFY(!ok);
        OutputDestination::fromKey(QStringLiteral("screen:"), &ok);
        QVERIFY(!ok);
        OutputDestination::fromKey(QStringLiteral("hdmi"), &ok);
        QVERIFY(!ok);
    }

    void onePlusSevenHasABigCornerAndASideColumn()
    {
        using L = MultiviewSettings::Layout;
        QCOMPARE(MultiviewSettings::cellRect(L::OnePlusSeven, 0), (MultiviewCellRect{0, 0, 3, 3}));
        QCOMPARE(MultiviewSettings::cellRect(L::OnePlusSeven, 3), (MultiviewCellRect{3, 2, 1, 1}));
        QCOMPARE(MultiviewSettings::cellRect(L::OnePlusSeven, 7), (MultiviewCellRect{3, 3, 1, 1}));
        QCOMPARE(MultiviewSettings::cellRect(L::Grid3x3, 5), (MultiviewCellRect{2, 1, 1, 1}));
    }

    void defaultCellsFillWithInputsThenEmpty()
    {
        const auto cells = MultiviewSettings::defaultCells(MultiviewSettings::Layout::Grid3x3, {7, 9});
        QCOMPARE(cells.size(), 9);
        QCOMPARE(cells.at(0), OutputSource::preview());
        QCOMPARE(cells.at(1), OutputSource::program());
        QCOMPARE(cells.at(2), OutputSource::ofInput(7));
        QCOMPARE(cells.at(3), OutputSource::ofInput(9));
        QCOMPARE(cells.at(8), OutputSource::none());
    }

    void presetKeepsOutputsAndMultiview()
    {
        Project project;
        project.name = QStringLiteral("Evento");
        project.outputs.outputs[1] = on(OutputSource::ofInput(3), {Kind::Screen, Projector.id});
        project.outputs.multiview.layout = MultiviewSettings::Layout::OnePlusSeven;
        project.outputs.multiview.cells[int(MultiviewSettings::Layout::OnePlusSeven)] = {OutputSource::ofInput(3)};
        project.outputs.multiview.clock = false;

        Project loaded;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &loaded, &error, nullptr));
        QCOMPARE(loaded.outputs, project.outputs);
    }

    void olderPresetGetsDefaults()
    {
        const OutputSettings settings = OutputSettings::fromMap({});
        QCOMPARE(settings, OutputSettings{});
    }
};

QTEST_GUILESS_MAIN(TestOutputRouting)
#include "tst_outputrouting.moc"
