#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "InputsController.h"
#include "MediaController.h"
#include "OverlayController.h"
#include "SwitcherController.h"

#include <QDir>
#include <QSignalSpy>
#include <QTemporaryFile>
#include <QTest>

using namespace take;
using take::test::FakeEngine;

class TestInputsController : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    InputsController *library = nullptr;

    static QVariantMap cameraDraft(const QString &name, const QString &device = QStringLiteral("cam-1"))
    {
        return {
            {QStringLiteral("kind"), int(InputKind::Camera)},
            {QStringLiteral("name"), name},
            {QStringLiteral("groups"), QStringList{QStringLiteral("cameras")}},
            {QStringLiteral("settings"), QVariantMap{{QStringLiteral("device"), device}}},
            {QStringLiteral("sourceLabel"), QStringLiteral("Câmera 1")},
        };
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        library = new InputsController(engine, inputs, switcher, overlays, this);
        switcher->reset(1, 4);
        overlays->reset({5, 9, NoInput, NoInput});
    }

    void cleanup()
    {
        delete library;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
    }

    // A automática vem sempre primeiro; depois só as que a câmera aceita, na ordem do Take.
    void cameraResolutionsAlwaysStartWithAuto()
    {
        engine->fakeResolutions = {QStringLiteral("1280x720"), QStringLiteral("1920x1080")};
        const QVariantList list = library->cameraResolutions(QStringLiteral("cam-1"));
        QCOMPARE(list.size(), 3);
        QCOMPARE(list.at(0).toMap().value(QStringLiteral("id")).toString(), QStringLiteral("auto"));
        QCOMPARE(list.at(1).toMap().value(QStringLiteral("id")).toString(), QStringLiteral("1920x1080"));
        QCOMPARE(list.at(1).toMap().value(QStringLiteral("width")).toInt(), 1920);
        QCOMPARE(list.at(1).toMap().value(QStringLiteral("height")).toInt(), 1080);
        QCOMPARE(list.at(2).toMap().value(QStringLiteral("id")).toString(), QStringLiteral("1280x720"));
        QCOMPARE(engine->resolutionQueries, QStringList{QStringLiteral("cam-1")});
    }

    // Sem câmera escolhida, o motor nem é consultado; resolução estranha do motor é ignorada.
    void cameraResolutionsWithoutDeviceIsOnlyAuto()
    {
        engine->fakeResolutions = {QStringLiteral("1920x1080"), QStringLiteral("123x45")};
        const QVariantList list = library->cameraResolutions(QString());
        QCOMPARE(list.size(), 1);
        QCOMPARE(list.first().toMap().value(QStringLiteral("id")).toString(), QStringLiteral("auto"));
        QVERIFY(engine->resolutionQueries.isEmpty());
        QCOMPARE(library->cameraResolutions(QStringLiteral("cam-1")).size(), 2);
    }

    // A tela mostra a resolução que vale: a gravada que a câmera não aceita aparece como automática.
    void effectiveResolutionFallsBackToAuto()
    {
        engine->fakeResolutions = {QStringLiteral("1920x1080")};
        QCOMPARE(library->effectiveResolution(QStringLiteral("cam-1"), QStringLiteral("1920x1080")),
                 QStringLiteral("1920x1080"));
        QCOMPARE(library->effectiveResolution(QStringLiteral("cam-1"), QStringLiteral("3840x2160")),
                 QStringLiteral("auto"));
        QCOMPARE(library->effectiveResolution(QString(), QStringLiteral("1920x1080")), QStringLiteral("auto"));
    }

    // O QML marca o id que o motor aplica: ausente ou desconhecido é Ajustar.
    void frameFitOfNormalizesUnknownIds()
    {
        QCOMPARE(library->frameFitOf({}), QStringLiteral("fit"));
        QCOMPARE(library->frameFitOf({{QStringLiteral("frameFit"), QStringLiteral("zoomed")}}), QStringLiteral("fit"));
        QCOMPARE(library->frameFitOf({{QStringLiteral("frameFit"), QStringLiteral("stretch")}}),
                 QStringLiteral("stretch"));
    }

    void frameFitOnlyForVideoSources()
    {
        QVERIFY(library->frameFitSupported(int(InputKind::Camera)));
        QVERIFY(library->frameFitSupported(int(InputKind::Stream)));
        QVERIFY(!library->frameFitSupported(int(InputKind::Image)));
        QVERIFY(!library->frameFitSupported(-1));
    }

    void addCreatesInputWithNextIdAndDetail()
    {
        QSignalSpy added(library, &InputsController::inputAdded);

        const int id = library->add(cameraDraft(QStringLiteral("Câmera Púlpito 2")));

        QCOMPARE(id, 10);
        QCOMPARE(inputs->count(), 10);
        QCOMPARE(inputs->find(id)->detail, QStringLiteral("Câmera · Câmera 1"));
        QCOMPARE(engine->addedInputs, QList<InputId>{10});
        QCOMPARE(added.count(), 1);
        QVERIFY(library->lastError().isEmpty());
    }

    // "Mandar direto para o preview" do diálogo: só com toPreview ligado o input novo vai ao preview.
    void addSendsToPreviewOnlyWhenAsked()
    {
        QVariantMap draft = cameraDraft(QStringLiteral("Câmera Lateral"));
        const int kept = library->add(draft);
        QCOMPARE(switcher->previewId(), 4); // sem toPreview: fica só na grade
        draft.insert(QStringLiteral("toPreview"), false);
        library->add(draft);
        QCOMPARE(switcher->previewId(), 4);
        draft.insert(QStringLiteral("toPreview"), true);
        const int sent = library->add(draft);
        QCOMPARE(switcher->previewId(), sent);
        QVERIFY(kept != sent);
    }

    void invalidDraftIsRefusedWithReason()
    {
        const int id = library->add(cameraDraft(QStringLiteral("Sem câmera"), QString()));

        QCOMPARE(id, NoInput);
        QCOMPARE(inputs->count(), 9);
        QVERIFY(engine->addedInputs.isEmpty());
        QVERIFY(!library->lastError().isEmpty());
    }

    void unavailableKindIsRefused()
    {
        const QVariantMap draft{{QStringLiteral("kind"), int(InputKind::Network)},
                                {QStringLiteral("name"), QStringLiteral("Câmera NDI")}};
        QCOMPARE(library->add(draft), NoInput);
        QVERIFY(library->check(draft).contains(QStringLiteral("NDI")));
    }

    void mediaRequiresAnExistingFile()
    {
        QVariantMap draft{{QStringLiteral("kind"), int(InputKind::Image)}, {QStringLiteral("name"), QStringLiteral("Logo")}};
        draft.insert(QStringLiteral("settings"), QVariantMap{{QStringLiteral("file"), QStringLiteral("/nao/existe.png")}});
        QVERIFY(!library->check(draft).isEmpty());

        QTemporaryFile file;
        QVERIFY(file.open());
        draft.insert(QStringLiteral("settings"), QVariantMap{{QStringLiteral("file"), file.fileName()}});
        QVERIFY(library->check(draft).isEmpty());
    }

    void renameKeepsKindAndDoesNotRebuildSource()
    {
        QVariantMap draft = library->draftFor(1);
        draft.insert(QStringLiteral("name"), QStringLiteral("Púlpito"));
        draft.insert(QStringLiteral("kind"), int(InputKind::Image)); // tentativa de trocar o tipo

        QVERIFY(library->update(1, draft));
        QCOMPARE(inputs->find(1)->name, QStringLiteral("Púlpito"));
        QCOMPARE(inputs->find(1)->kind, InputKind::Camera);
        QVERIFY(engine->updatedInputs.isEmpty()); // só o nome mudou
    }

    void changingSettingsRebuildsSource()
    {
        QVariantMap draft = library->draftFor(1);
        draft.insert(QStringLiteral("settings"), QVariantMap{{QStringLiteral("device"), QStringLiteral("cam-2")}});
        QVERIFY(library->update(1, draft));
        QCOMPARE(engine->updatedInputs, QList<InputId>{1});
    }

    // Vídeo com arquivo de verdade (a validação pede que exista), repetição desligada.
    int addVideo(QTemporaryFile &file)
    {
        file.setFileTemplate(QDir::tempPath() + QStringLiteral("/take-XXXXXX.mp4"));
        if (!file.open())
            return NoInput;
        return library->add({{QStringLiteral("kind"), int(InputKind::Video)},
                             {QStringLiteral("name"), QStringLiteral("Abertura")},
                             {QStringLiteral("settings"),
                              QVariantMap{{QStringLiteral("file"), file.fileName()}, {QStringLiteral("loop"), false}}}});
    }

    // Painel de propriedades aberto, ↻ da barra de mídia ligado, painel salvo (só o nome
    // mudou): a repetição do ↻ fica e a fonte no ar não é recriada.
    void savingPropertiesKeepsTheLoopChangedByTheMediaBar()
    {
        QTemporaryFile file;
        const int id = addVideo(file);
        QVERIFY(id != NoInput);
        MediaController media(engine, inputs);
        QVariantMap draft = library->draftFor(id); // o painel abre
        media.toggleLoop(id);                      // ↻ na barra
        draft.insert(QStringLiteral("name"), QStringLiteral("Abertura do evento"));

        QVERIFY(library->update(id, draft));
        QVERIFY(inputs->find(id)->settings.value(QStringLiteral("loop")).toBool());
        QCOMPARE(inputs->find(id)->name, QStringLiteral("Abertura do evento"));
        QVERIFY(engine->updatedInputs.isEmpty());
        QCOMPARE(engine->loopingCalls, (QList<QPair<InputId, bool>>{{id, true}}));
    }

    // "Repetir" mudado no painel: vale, e vai ao motor na mesma fonte (sem recriar).
    void loopChangedInPropertiesUpdatesTheSourceInPlace()
    {
        QTemporaryFile file;
        const int id = addVideo(file);
        QVERIFY(id != NoInput);
        QVariantMap draft = library->draftFor(id);
        QVariantMap settings = draft.value(QStringLiteral("settings")).toMap();
        settings.insert(QStringLiteral("loop"), true);
        draft.insert(QStringLiteral("settings"), settings);

        QVERIFY(library->update(id, draft));
        QVERIFY(inputs->find(id)->settings.value(QStringLiteral("loop")).toBool());
        QVERIFY(engine->updatedInputs.isEmpty());
        QCOMPARE(engine->loopingCalls, (QList<QPair<InputId, bool>>{{id, true}}));
    }

    void duplicateCopiesWithNewIdAndName()
    {
        const int copy = library->duplicate(4);
        QCOMPARE(copy, 10);
        QCOMPARE(inputs->find(copy)->name, QStringLiteral("Boas-vindas (cópia)"));
        QCOMPARE(inputs->find(copy)->slide.title, inputs->find(4)->slide.title);
    }

    void removingAnInputTakesItOffAirFirst()
    {
        library->remove(1); // está no program
        library->remove(9); // está no overlay 2

        QCOMPARE(switcher->programId(), NoInput);
        QCOMPARE(switcher->previewId(), 4);
        QCOMPARE(overlays->channels()[1], NoInput);
        QCOMPARE(overlays->channels()[0], 5);
        QCOMPARE(engine->removedInputs, (QList<InputId>{1, 9}));
        QCOMPARE(inputs->count(), 7);
    }

    void removingRenumbersFollowingInputs()
    {
        QSignalSpy changed(inputs, &QAbstractItemModel::dataChanged);
        library->remove(2);
        QCOMPARE(inputs->index(1).data(InputModel::NumberRole).toInt(), 2);
        QCOMPARE(inputs->index(1).data(InputModel::InputIdRole).toInt(), 3);
        QVERIFY(changed.count() > 0);
    }

    void newDraftSuggestsNumberedName()
    {
        const QVariantMap draft = library->newDraft(int(InputKind::Camera));
        QCOMPARE(draft.value(QStringLiteral("name")).toString(), QStringLiteral("Câmera 4"));
    }

    void nextAndPreviousGoToEngine()
    {
        library->next(7);
        library->previous(7);
        library->next(999); // input inexistente: ignorado
        QCOMPARE(engine->sequenceSteps, (QList<QPair<InputId, int>>{{7, +1}, {7, -1}}));
    }

    void devicesComeFromEngine()
    {
        const QVariantList cameras = library->devices(int(InputKind::Camera));
        QCOMPARE(cameras.size(), 1);
        QCOMPARE(cameras.constFirst().toMap().value(QStringLiteral("id")).toString(), QStringLiteral("cam-1"));
    }
};

QTEST_GUILESS_MAIN(TestInputsController)
#include "tst_inputscontroller.moc"
