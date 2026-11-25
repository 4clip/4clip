#include "FakeEngine.h"
#include "InputModel.h"
#include "MultiviewController.h"
#include "MultiviewModel.h"
#include "SwitcherController.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

constexpr InputId Pulpit = 1;
constexpr InputId Choir = 2;
constexpr InputId Slides = 3;

QList<Input> makeInputs()
{
    QList<Input> list;
    const std::pair<InputId, const char *> names[] = {{Pulpit, "Púlpito"}, {Choir, "Coral"}, {Slides, "Slides"}};
    for (const auto &[id, name] : names) {
        Input input;
        input.id = id;
        input.name = QString::fromUtf8(name);
        list.append(input);
    }
    return list;
}

} // namespace

class TestMultiviewController : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    MultiviewController *multiview = nullptr;

    QVariant cell(int index, int role) const
    {
        return multiview->cells()->data(multiview->cells()->index(index), role);
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeInputs());
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        switcher->reset(Pulpit, Choir);
        multiview = new MultiviewController(inputs, switcher, this);
    }

    void cleanup()
    {
        delete multiview;
        delete switcher;
        delete inputs;
        delete engine;
    }

    void defaultIsThreeByThreeWithPreviewProgramAndInputs()
    {
        QCOMPARE(multiview->layout(), QStringLiteral("3x3"));
        QCOMPARE(multiview->cells()->rowCount(), 9);
        QCOMPARE(cell(0, MultiviewModel::SourceKindRole).toString(), QStringLiteral("preview"));
        QCOMPARE(cell(1, MultiviewModel::SourceKindRole).toString(), QStringLiteral("program"));
        QCOMPARE(cell(4, MultiviewModel::NameRole).toString(), QStringLiteral("Slides"));
        QCOMPARE(cell(4, MultiviewModel::InputNumberRole).toInt(), 3);
        QCOMPARE(cell(8, MultiviewModel::SourceKindRole).toString(), QStringLiteral("none"));
    }

    void tallyFollowsTheSwitcher()
    {
        QCOMPARE(cell(2, MultiviewModel::TallyRole).toString(), QStringLiteral("program")); // Púlpito no ar
        QCOMPARE(cell(3, MultiviewModel::TallyRole).toString(), QStringLiteral("preview")); // Coral no preview

        QSignalSpy changed(multiview->cells(), &QAbstractItemModel::dataChanged);
        switcher->cut();
        QCOMPARE(cell(2, MultiviewModel::TallyRole).toString(), QStringLiteral("preview"));
        QCOMPARE(cell(3, MultiviewModel::TallyRole).toString(), QStringLiteral("program"));
        for (const QList<QVariant> &args : changed)
            QCOMPARE(args.at(2).value<QList<int>>(), QList<int>{MultiviewModel::TallyRole});
    }

    void tallyOffClearsTheBorders()
    {
        multiview->setOption(QStringLiteral("tally"), false);
        QCOMPARE(cell(1, MultiviewModel::TallyRole).toString(), QString());
        QCOMPARE(cell(2, MultiviewModel::TallyRole).toString(), QString());
        QVERIFY(!multiview->settings().tally);
    }

    void eachLayoutKeepsItsOwnCells()
    {
        multiview->setCellSource(8, QStringLiteral("input:%1").arg(Slides));
        multiview->setLayout(QStringLiteral("2x2"));
        QCOMPARE(multiview->cells()->rowCount(), 4);
        QCOMPARE(multiview->gridSize(), 2);
        multiview->setLayout(QStringLiteral("3x3"));
        QCOMPARE(cell(8, MultiviewModel::InputIdRole).toInt(), Slides);
    }

    void onePlusSevenPutsProgramInTheBigCell()
    {
        multiview->setLayout(QStringLiteral("1+7"));
        QCOMPARE(cell(0, MultiviewModel::SourceKindRole).toString(), QStringLiteral("program"));
        QCOMPARE(cell(0, MultiviewModel::ColumnSpanRole).toInt(), 3);
        QCOMPARE(multiview->gridSize(), 4);
    }

    void invalidChoicesAreIgnored()
    {
        QSignalSpy layout(multiview, &MultiviewController::layoutChanged);
        QSignalSpy options(multiview, &MultiviewController::optionsChanged);
        QSignalSpy cells(multiview->cells(), &QAbstractItemModel::dataChanged);
        multiview->setLayout(QStringLiteral("5x5"));
        multiview->setLayout(QStringLiteral("3x3")); // já é o atual
        multiview->setCellSource(9, QStringLiteral("program"));
        multiview->setCellSource(0, QStringLiteral("multiview")); // multiview dentro dele mesmo
        multiview->setCellSource(0, QStringLiteral("input:99"));
        multiview->setOption(QStringLiteral("radar"), true);
        multiview->setOption(QStringLiteral("clock"), true); // já ligado
        QCOMPARE(layout.count(), 0);
        QCOMPARE(options.count(), 0);
        QCOMPARE(cells.count(), 0);
    }

    void deletedInputBecomesAnEmptyCell()
    {
        inputs->remove(Slides);
        QCOMPARE(cell(4, MultiviewModel::SourceKindRole).toString(), QStringLiteral("none"));
    }

    // O InputModel reaproveita o id do último input: o quadro não pode mostrar o novo sozinho.
    void chosenCellOfADeletedInputStaysEmptyWhenTheIdIsReused()
    {
        multiview->setCellSource(0, QStringLiteral("input:%1").arg(Slides));
        inputs->remove(Slides);
        Input opening;
        opening.id = inputs->nextId();
        opening.name = QStringLiteral("Vídeo de abertura");
        QCOMPARE(opening.id, Slides);
        inputs->append(opening);
        QCOMPARE(cell(0, MultiviewModel::SourceKindRole).toString(), QStringLiteral("none"));
        const auto chosen = multiview->settings().cells[int(MultiviewSettings::Layout::Grid3x3)];
        QCOMPARE(chosen.at(0), OutputSource::none());
    }

    void presetCellOfAMissingInputIsDropped()
    {
        constexpr InputId Missing = 4;
        MultiviewSettings preset;
        preset.cells[int(MultiviewSettings::Layout::Grid3x3)] = {OutputSource::ofInput(Missing)};
        multiview->reset(preset);
        Input added;
        added.id = Missing;
        added.name = QStringLiteral("Novo");
        inputs->append(added);
        QCOMPARE(cell(0, MultiviewModel::SourceKindRole).toString(), QStringLiteral("none"));
    }

    void renamedInputUpdatesTheCell()
    {
        Input renamed = *inputs->find(Choir);
        renamed.name = QStringLiteral("Coral jovem");
        inputs->replace(renamed);
        QCOMPARE(cell(3, MultiviewModel::NameRole).toString(), QStringLiteral("Coral jovem"));
    }

    void resetLoadsThePresetAndRestoreGoesBackToDefaults()
    {
        MultiviewSettings settings;
        settings.layout = MultiviewSettings::Layout::Grid2x2;
        settings.names = false;
        QSignalSpy layout(multiview, &MultiviewController::layoutChanged);
        multiview->reset(settings);
        QCOMPARE(layout.count(), 1);
        QVERIFY(!multiview->names());

        multiview->restoreDefaults();
        QCOMPARE(multiview->settings(), MultiviewSettings{});
    }

    void sourcesDoNotOfferTheMultiviewItself()
    {
        for (const QVariant &choice : multiview->sources())
            QVERIFY(choice.toMap().value(QStringLiteral("id")) != QStringLiteral("multiview"));
    }

    void metersOffShowNoMeter()
    {
        QVERIFY(!multiview->meters());
        for (int i = 0; i < multiview->cells()->rowCount(); ++i)
            QVERIFY(!cell(i, MultiviewModel::MeterRole).toBool());
    }

    // Program sempre; Input e Preview pelo tipo do input (Título não tem som); vazio não.
    void metersOnShowMeterOnlyWhereThereIsSound()
    {
        Input slides = *inputs->find(Slides);
        slides.kind = InputKind::Title;
        QVERIFY(inputs->replace(slides));
        multiview->setOption(QStringLiteral("meters"), true);

        QVERIFY(cell(0, MultiviewModel::MeterRole).toBool()); // preview: Coral (câmera)
        QVERIFY(cell(1, MultiviewModel::MeterRole).toBool()); // program
        QVERIFY(cell(2, MultiviewModel::MeterRole).toBool());
        QVERIFY(cell(3, MultiviewModel::MeterRole).toBool());
        QVERIFY(!cell(4, MultiviewModel::MeterRole).toBool()); // título
        QVERIFY(!cell(8, MultiviewModel::MeterRole).toBool()); // vazio

        switcher->selectPreview(Slides);
        QVERIFY(!cell(0, MultiviewModel::MeterRole).toBool()); // preview segue o tipo do input
    }

    void mutingAnInputDimsItsCell()
    {
        multiview->setOption(QStringLiteral("meters"), true);
        QSignalSpy sources(multiview, &MultiviewController::sourcesChanged);
        inputs->toggleMute(Choir);
        QVERIFY(cell(3, MultiviewModel::MutedRole).toBool());
        QVERIFY(cell(0, MultiviewModel::MutedRole).toBool()); // Coral também no preview
        QVERIFY(cell(3, MultiviewModel::MeterRole).toBool()); // mudo esmaece, não tira o medidor
        QVERIFY(!cell(2, MultiviewModel::MutedRole).toBool());
        QCOMPARE(sources.count(), 0);

        inputs->toggleMute(Pulpit);
        QVERIFY(!cell(1, MultiviewModel::MutedRole).toBool()); // o program não esmaece pelo input
    }

    void changingKindUpdatesTheMeter()
    {
        multiview->setOption(QStringLiteral("meters"), true);
        Input pulpit = *inputs->find(Pulpit);
        pulpit.kind = InputKind::Image;
        QVERIFY(inputs->replace(pulpit));
        QVERIFY(!cell(2, MultiviewModel::MeterRole).toBool());
    }

    void levelUpdateTouchesOnlyLevelRoles()
    {
        MultiviewModel *model = multiview->cells();
        QSignalSpy changed(model, &QAbstractItemModel::dataChanged);
        model->setLevels(2, -10.0, -12.0);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(changed.first().at(2).value<QList<int>>(),
                 (QList<int>{MultiviewModel::LevelLeftRole, MultiviewModel::LevelRightRole}));
        QCOMPARE(cell(2, MultiviewModel::LevelLeftRole).toDouble(), -10.0);
        QCOMPARE(cell(2, MultiviewModel::LevelRightRole).toDouble(), -12.0);

        model->setLevels(2, -10.0, -12.0);
        QCOMPARE(changed.count(), 1);
    }

    void levelsSurviveARefreshOfTheSameLayout()
    {
        multiview->cells()->setLevels(2, -10.0, -12.0);
        switcher->cut();
        QCOMPARE(cell(2, MultiviewModel::LevelLeftRole).toDouble(), -10.0);
    }

    void newLayoutResetsLevels()
    {
        multiview->cells()->setLevels(2, -10.0, -12.0);
        multiview->setLayout(QStringLiteral("2x2"));
        for (int i = 0; i < multiview->cells()->rowCount(); ++i) {
            QCOMPARE(cell(i, MultiviewModel::LevelLeftRole).toDouble(), AudioVolume::MinDb);
            QCOMPARE(cell(i, MultiviewModel::LevelRightRole).toDouble(), AudioVolume::MinDb);
        }
    }

    void setLevelsIgnoresInvalidRow()
    {
        QSignalSpy changed(multiview->cells(), &QAbstractItemModel::dataChanged);
        multiview->cells()->setLevels(-1, -10.0, -10.0);
        multiview->cells()->setLevels(99, -10.0, -10.0);
        QCOMPARE(changed.count(), 0);
    }
};

QTEST_GUILESS_MAIN(TestMultiviewController)
#include "tst_multiviewcontroller.moc"
