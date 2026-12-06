#include "CameraCatalog.h"
#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputDraft.h"
#include "InputModel.h"
#include "InputsController.h"
#include "MediaController.h"
#include "NdiSource.h"
#include "OverlayController.h"
#include "SwitcherController.h"

#include <QDir>
#include <QSignalSpy>
#include <QTemporaryFile>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

class TestInputsController : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    InputsController *library = nullptr;

    static QVariantMap ndiDraft(const QString &source)
    {
        NdiSource ndi;
        ndi.ndiName = source;
        return {
            {QStringLiteral("kind"), int(InputKind::Network)},
            {QStringLiteral("name"), QStringLiteral("Câmera NDI")},
            {QStringLiteral("settings"), ndi.toSettings()},
        };
    }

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
        overlays->reset({5, 9, NoInput});
    }

    void cleanup()
    {
        delete library;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
    }

    // A automática vem sempre primeiro; depois só as que a câmera aceita, na ordem do 4clip.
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

    // Trilho do Adicionar input: o NDI depende do runtime que o motor achou.
    void ndiKindFollowsTheEngineRuntime_data()
    {
        QTest::addColumn<int>("state");
        QTest::addColumn<bool>("available");
        QTest::addColumn<QString>("reasonPart");
        QTest::newRow("pronto") << int(RuntimeState::Ready) << true << QString();
        QTest::newRow("sem runtime") << int(RuntimeState::Missing) << false << QStringLiteral("Instale");
        QTest::newRow("versão antiga") << int(RuntimeState::Incomplete) << false << QStringLiteral("Atualize");
        QTest::newRow("motor sem NDI") << int(RuntimeState::NotInThisEngine) << false << QStringLiteral("motor");
    }

    void ndiKindFollowsTheEngineRuntime()
    {
        QFETCH(int, state);
        QFETCH(bool, available);
        QFETCH(QString, reasonPart);
        engine->ndi = RuntimeState(state);

        QVariantMap ndi;
        for (const QVariant &kind : library->kinds()) {
            if (kind.toMap().value(QStringLiteral("kind")).toInt() == int(InputKind::Network))
                ndi = kind.toMap();
        }
        QCOMPARE(ndi.value(QStringLiteral("available")).toBool(), available);
        const QString reason = ndi.value(QStringLiteral("reason")).toString();
        QCOMPARE(reason.isEmpty(), available);
        QVERIFY2(reason.contains(reasonPart), qPrintable(reason));
    }

    // Sem runtime, nem um rascunho com fonte escolhida passa (preset vindo de outro computador).
    void ndiWithoutRuntimeIsRefusedWithTheReason()
    {
        engine->ndi = RuntimeState::Missing;
        const QVariantMap draft = ndiDraft(QStringLiteral("PULPITO-CAM (Câmera 1)"));
        QCOMPARE(library->add(draft), NoInput);
        QVERIFY(library->lastError().contains(QStringLiteral("NDI Tools")));
        QVERIFY(engine->addedInputs.isEmpty());
    }

    void ndiWithoutSourceIsRefused()
    {
        const QVariantMap draft = ndiDraft(QString());
        QCOMPARE(library->add(draft), NoInput);
        QCOMPARE(library->check(draft), NdiSource().problem());
    }

    void ndiWithSourceIsAddedWithTheSourceAsDetail()
    {
        const int id = library->add(ndiDraft(QStringLiteral("PULPITO-CAM (Câmera 1)")));
        QVERIFY(id != NoInput);
        QCOMPARE(engine->addedInputs, QList<InputId>{id});
        QCOMPARE(inputs->find(id)->detail, QStringLiteral("NDI · PULPITO-CAM (Câmera 1)"));
        // Ao reabrir nas propriedades, o detalhe não se repete.
        QCOMPARE(InputDraft::toInput(library->draftFor(id), id).detail, inputs->find(id)->detail);
    }

    // O receptor NDI escolhe na criação se recebe o som: mudar recria a fonte (o Stream só cala).
    void ndiAudioChangeRebuildsTheSource()
    {
        const int id = library->add(ndiDraft(QStringLiteral("PULPITO-CAM (Câmera 1)")));
        QVariantMap draft = library->draftFor(id);
        QVariantMap settings = draft.value(QStringLiteral("settings")).toMap();
        settings.insert(QStringLiteral("receiveAudio"), false);
        draft.insert(QStringLiteral("settings"), settings);

        QVERIFY(library->update(id, draft));

        QCOMPARE(engine->updatedInputs, QList<InputId>{id});
        QVERIFY(engine->streamAudioCalls.isEmpty());
    }

    // Minimizar é só da grade: o motor não refaz a fonte, e salvar as propriedades não desfaz.
    void minimizingStaysInTheGridAndSurvivesEdits()
    {
        library->toggleMinimized(1);
        QVERIFY(inputs->find(1)->minimized);
        QVERIFY(engine->updatedInputs.isEmpty());

        QVariantMap draft = library->draftFor(1);
        draft.insert(QStringLiteral("name"), QStringLiteral("Câmera do púlpito"));
        QVERIFY(library->update(1, draft));
        QVERIFY(inputs->find(1)->minimized);

        library->toggleMinimized(1);
        QVERIFY(!inputs->find(1)->minimized);
        library->toggleMinimized(999); // id do QML que não existe: nada acontece
    }

    void reconnectRebuildsAnNdiInput()
    {
        const int id = library->add(ndiDraft(QStringLiteral("PULPITO-CAM (Câmera 1)")));
        library->reconnect(id);
        QCOMPARE(engine->updatedInputs, QList<InputId>{id});
        library->reconnect(1); // câmera: não reconecta
        QCOMPARE(engine->updatedInputs, QList<InputId>{id});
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
        file.setFileTemplate(QDir::tempPath() + QStringLiteral("/fourclip-XXXXXX.mp4"));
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

    // Título novo começa como lower third (o modelo marcado no mockup AddTitle).
    void newTitleDraftStartsAsLowerThird()
    {
        const QVariantMap draft = library->newDraft(int(InputKind::Title));
        QCOMPARE(draft.value(QStringLiteral("slideLayout")).toString(), QStringLiteral("lowerThird"));
    }

    // Trocar o modelo recria a fonte (o desenho muda) e o detalhe da grade acompanha; voltar para
    // tela cheia tira o "lower third" do detalhe.
    void changingTitleLayoutRebuildsSourceAndDetail()
    {
        QVariantMap draft = library->draftFor(4); // Boas-vindas, tela cheia
        QCOMPARE(draft.value(QStringLiteral("slideLayout")).toString(), QStringLiteral("fullScreen"));
        draft.insert(QStringLiteral("slideLayout"), QStringLiteral("lowerThird"));
        QVERIFY(library->update(4, draft));
        QCOMPARE(engine->updatedInputs, QList<InputId>{4});
        QCOMPARE(inputs->find(4)->slide.layout, SlideLayout::LowerThird);
        QCOMPARE(inputs->find(4)->detail, QStringLiteral("Título · lower third"));
        QCOMPARE(inputs->get(4).value(QStringLiteral("slideLayout")).toString(), QStringLiteral("lowerThird"));

        draft = library->draftFor(4);
        draft.insert(QStringLiteral("slideLayout"), QStringLiteral("fullScreen"));
        QVERIFY(library->update(4, draft));
        QCOMPARE(inputs->find(4)->slide.layout, SlideLayout::FullScreen);
        QCOMPARE(inputs->find(4)->detail, QStringLiteral("Título"));
    }

    void nextAndPreviousGoToEngine()
    {
        library->next(7);
        library->previous(7);
        library->next(999); // input inexistente: ignorado
        QCOMPARE(engine->sequenceSteps, (QList<QPair<InputId, int>>{{7, +1}, {7, -1}}));
    }

    // As câmeras vêm da leitura do motor (scanCameras), guardada: pedir a lista não enumera.
    void devicesComeFromEngineScan()
    {
        QVERIFY(library->devices(int(InputKind::Camera)).isEmpty());
        library->cameras()->refresh();
        QTRY_COMPARE(library->devices(int(InputKind::Camera)).size(), 1);
        const QVariantList cameras = library->devices(int(InputKind::Camera));
        QCOMPARE(cameras.constFirst().toMap().value(QStringLiteral("id")).toString(), QStringLiteral("cam-1"));
        QCOMPARE(engine->deviceQueries, 1); // só a leitura pedida; as consultas à lista não contam
    }
};

QTEST_GUILESS_MAIN(TestInputsController)
#include "tst_inputscontroller.moc"
