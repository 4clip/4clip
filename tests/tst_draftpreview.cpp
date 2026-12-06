#include "DraftPreview.h"
#include "DraftPreviewController.h"
#include "FakeEngine.h"
#include "InputDraft.h"
#include "InputModel.h"
#include "SimulatedEngine.h"
#include "ThumbnailHost.h"

#include <QImage>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Prévia ao vivo do "Adicionar input": debounce, um rascunho por vez, validação e limpeza.
class TestDraftPreview : public QObject
{
    Q_OBJECT

private:
    static constexpr int DebounceMs = 30;
    static constexpr int WaitMs = DebounceMs * 4;

    static QVariantMap titleDraft(const QString &text, const QString &name = {})
    {
        return {{QStringLiteral("kind"), int(InputKind::Title)},
                {QStringLiteral("name"), name},
                {QStringLiteral("slideText"), text}};
    }

    static QVariantMap fileDraft(InputKind::Value kind, const QString &file)
    {
        return {{QStringLiteral("kind"), int(kind)}, {QStringLiteral("settings"), QVariantMap{{QStringLiteral("file"), file}}}};
    }

    static QVariantMap cameraDraft(const QString &device)
    {
        return {{QStringLiteral("kind"), int(InputKind::Camera)},
                {QStringLiteral("settings"), QVariantMap{{QStringLiteral("device"), device}}}};
    }

    QString imageFile()
    {
        QImage picture(64, 36, QImage::Format_RGB32);
        picture.fill(Qt::blue);
        const QString path = m_dir.filePath(QStringLiteral("logo.png"));
        picture.save(path);
        return path;
    }

    QTemporaryDir m_dir;

private slots:
    void sendsOnlyTheLastDraftAfterTheDebounce()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);

        preview.show(titleDraft(QStringLiteral("B")));
        preview.show(titleDraft(QStringLiteral("Bem")));
        preview.show(titleDraft(QStringLiteral("Bem-vindos")));
        QCOMPARE(preview.status(), DraftPreviewController::Pending);
        QVERIFY(engine.draftPreviews.isEmpty());

        QTRY_COMPARE(preview.status(), DraftPreviewController::Showing);
        QCOMPARE(engine.draftPreviews.size(), 1);
        QCOMPARE(engine.draftPreviews.first().slide.body, QStringLiteral("Bem-vindos"));
    }

    void sourceSentToTheEngineIsMutedAndOutsideTheProject()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        QVariantMap draft = titleDraft(QStringLiteral("Avisos"), QStringLiteral("Título do pastor"));
        draft.insert(QStringLiteral("groups"), QStringList{QStringLiteral("louvor")});
        draft.insert(QStringLiteral("layers"), QVariantList{QVariantMap{{QStringLiteral("input"), 3}}});

        preview.show(draft);
        QTRY_COMPARE(engine.draftPreviews.size(), 1);
        const Input sent = engine.draftPreviews.first();
        QCOMPARE(sent.id, NoInput);
        QVERIFY(sent.muted);
        QVERIFY(sent.groups.isEmpty());
        QVERIFY(sent.layers.isEmpty());
        QVERIFY(sent.triggers.isEmpty());
        QVERIFY(engine.addedInputs.isEmpty()); // nada entra no projeto
    }

    void renamingDoesNotRecreateTheSource()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        preview.show(cameraDraft(QStringLiteral("cam-1")));
        QTRY_COMPARE(engine.draftPreviews.size(), 1);

        QVariantMap renamed = cameraDraft(QStringLiteral("cam-1"));
        renamed.insert(QStringLiteral("name"), QStringLiteral("Câmera Púlpito"));
        preview.show(renamed);
        QCOMPARE(preview.status(), DraftPreviewController::Showing);
        QTest::qWait(WaitMs);
        QCOMPARE(engine.draftPreviews.size(), 1);
        QCOMPARE(engine.draftClears, 0);
    }

    void changingTheSourceReplacesTheOnlyDraft()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        preview.show(cameraDraft(QStringLiteral("cam-1")));
        QTRY_COMPARE(engine.draftPreviews.size(), 1);

        preview.show(cameraDraft(QStringLiteral("cam-2")));
        QTRY_COMPARE(engine.draftPreviews.size(), 2);
        QCOMPARE(engine.draftPreviews.last().settings.value(QStringLiteral("device")).toString(),
                 QStringLiteral("cam-2"));
    }

    void missingFileShowsTheWarningWithoutASource()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        preview.show(fileDraft(InputKind::Image, m_dir.filePath(QStringLiteral("sumiu.png"))));

        QCOMPARE(preview.status(), DraftPreviewController::Problem);
        QVERIFY(preview.problem().contains(QStringLiteral("sumiu.png")));
        QTest::qWait(WaitMs);
        QVERIFY(engine.draftPreviews.isEmpty());
    }

    void existingFileIsShown()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        const QString file = imageFile();
        preview.show(fileDraft(InputKind::Image, file));
        QTRY_COMPARE(preview.status(), DraftPreviewController::Showing);
        QCOMPARE(engine.draftPreviews.last().settings.value(QStringLiteral("file")).toString(), file);
        QVERIFY(preview.problem().isEmpty());
    }

    // Falhava antes: a apresentação convertida depois de escolhida deixava a prévia vazia.
    void finishedConversionRefreshesTheDraftOfThatFile()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        const QString file = imageFile();
        preview.show(fileDraft(InputKind::Image, file));
        QTRY_COMPARE(engine.draftPreviews.size(), 1);

        preview.refreshFile(m_dir.filePath(QStringLiteral("outra.pptx")));
        QCOMPARE(engine.draftPreviews.size(), 1);
        preview.refreshFile(file);
        QCOMPARE(engine.draftPreviews.size(), 2);
        QCOMPARE(engine.draftPreviews.last().settings.value(QStringLiteral("file")).toString(), file);
    }

    void invalidDraftDropsTheSourceAtOnce()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        preview.show(fileDraft(InputKind::Image, imageFile()));
        QTRY_COMPARE(engine.draftPreviews.size(), 1);

        preview.show(fileDraft(InputKind::Image, m_dir.filePath(QStringLiteral("outro.png"))));
        QCOMPARE(engine.draftClears, 1); // sem esperar o debounce: a fonte velha não fica na tela
        QCOMPARE(preview.status(), DraftPreviewController::Problem);
    }

    void pendingDraftIsDroppedWhenItBecomesInvalid()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        preview.show(titleDraft(QStringLiteral("Avisos")));
        preview.show(titleDraft(QString()));
        QCOMPARE(preview.status(), DraftPreviewController::Empty);
        QTest::qWait(WaitMs);
        QVERIFY(engine.draftPreviews.isEmpty());
        QCOMPARE(engine.draftClears, 0); // o motor nunca teve fonte
    }

    void nothingChosenIsEmpty()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        preview.show(cameraDraft(QString()));
        QCOMPARE(preview.status(), DraftPreviewController::Empty);
        QVERIFY(preview.problem().isEmpty());
    }

    // NDI: sem fonte escolhida, nada; com fonte, a prévia vai ao motor e o sinal começa
    // "conectando", como no Stream.
    void ndiDraftNeedsASourceAndMeasuresTheSignal()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        QVariantMap draft{{QStringLiteral("kind"), int(InputKind::Network)}};

        preview.show(draft);
        QCOMPARE(preview.status(), DraftPreviewController::Empty);

        draft.insert(QStringLiteral("settings"), QVariantMap{{QStringLiteral("ndiName"), QStringLiteral("SALA-2 (Câmera 1)")}});
        preview.show(draft);
        QTRY_COMPARE(preview.status(), DraftPreviewController::Showing);
        QCOMPARE(preview.feed(), DraftPreviewController::CaptureFeed);
        QCOMPARE(preview.signalState(), int(InputSignal::Connecting));
        QCOMPARE(engine.draftPreviews.size(), 1);
        QVERIFY(engine.draftPreviews.first().muted);
    }

    // Sem o NDI neste computador, o rascunho com fonte (vinda de --open ou do rascunho anterior)
    // não vai ao motor: antes ficava "Conectando" para sempre.
    void ndiDraftWithoutTheRuntimeIsUnsupported()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        engine.ndi = RuntimeState::Missing;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);

        preview.show({{QStringLiteral("kind"), int(InputKind::Network)},
                      {QStringLiteral("settings"), QVariantMap{{QStringLiteral("ndiName"), QStringLiteral("PC (Câmera)")}}}});

        QCOMPARE(preview.status(), DraftPreviewController::Unsupported);
        QTest::qWait(WaitMs);
        QVERIFY(engine.draftPreviews.isEmpty());
        QCOMPARE(preview.signalState(), int(InputSignal::None));
    }

    void pluginHasNoLivePreview()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        preview.show({{QStringLiteral("kind"), int(InputKind::Plugin)}});
        QCOMPARE(preview.status(), DraftPreviewController::Unsupported);
        QTest::qWait(WaitMs);
        QVERIFY(engine.draftPreviews.isEmpty());
    }

    void clearReleasesTheSourceOnce()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        preview.show(titleDraft(QStringLiteral("Avisos")));
        QTRY_COMPARE(engine.draftPreviews.size(), 1);

        preview.clear();
        preview.clear();
        QCOMPARE(engine.draftClears, 1);
        QCOMPARE(preview.status(), DraftPreviewController::Empty);
    }

    void clearCancelsAPendingDraft()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        preview.show(titleDraft(QStringLiteral("Avisos")));
        preview.clear();
        QTest::qWait(WaitMs);
        QVERIFY(engine.draftPreviews.isEmpty());
        QCOMPARE(engine.draftClears, 0);
    }

    void destroyingTheControllerReleasesTheSource()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        {
            DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
            preview.show(titleDraft(QStringLiteral("Avisos")));
            QTRY_COMPARE(engine.draftPreviews.size(), 1);
        }
        QCOMPARE(engine.draftClears, 1);
    }

    void statusSignalOnlyWhenItChanges()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        QSignalSpy changed(&preview, &DraftPreviewController::statusChanged);
        preview.show(cameraDraft(QString()));
        preview.show(cameraDraft(QString()));
        QCOMPARE(changed.count(), 0); // já começa Empty

        preview.show(fileDraft(InputKind::Image, m_dir.filePath(QStringLiteral("a.png"))));
        preview.show(fileDraft(InputKind::Image, m_dir.filePath(QStringLiteral("a.png"))));
        QCOMPARE(changed.count(), 1);
    }

    void simulatedEngineDrawsTheDraftFrame()
    {
        SimulatedEngine engine;
        ThumbnailHost host(&engine);
        QVERIFY(!host.availableFor(1));            // as outras miniaturas continuam sem quadro
        QVERIFY(host.availableFor(DraftThumbnailKey));

        QSignalSpy frames(&engine, &Engine::thumbnailReady);
        Input title = DraftPreview::sourceOf(Input{});
        title.kind = InputKind::Title;
        title.slide = {QStringLiteral("Bem-vindos"), QStringLiteral("Evento de domingo")};
        engine.setDraftPreview(title);
        QCOMPARE(frames.count(), 1);
        QCOMPARE(frames.last().at(0).toInt(), DraftThumbnailKey);
        QVERIFY(!frames.last().at(1).value<QImage>().isNull());

        engine.clearDraftPreview();
        QVERIFY(frames.last().at(1).value<QImage>().isNull());
    }

    // Falhava antes: o controlador ia a Pending/Showing ("Preparando a prévia…" para sempre).
    void engineWithoutDraftPreviewIsUnsupported()
    {
        FakeEngine engine; // sem miniaturas nem prévia
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        preview.show(titleDraft(QStringLiteral("Avisos")));
        QCOMPARE(preview.status(), DraftPreviewController::Unsupported);
        QTest::qWait(WaitMs);
        QVERIFY(engine.draftPreviews.isEmpty());
    }

    // Falhava antes: a prévia abria uma segunda sessão na câmera que já é input (talvez no ar).
    void cameraAlreadyInTheProjectIsNotOpenedAgain()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        Input pulpit;
        pulpit.id = 4;
        pulpit.kind = InputKind::Camera;
        pulpit.name = QStringLiteral("Câmera Púlpito");
        pulpit.settings.insert(QStringLiteral("device"), QStringLiteral("cam-1"));
        inputs.setInputs({pulpit});
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);

        preview.show(cameraDraft(QStringLiteral("cam-1")));
        QCOMPARE(preview.status(), DraftPreviewController::Sharing);
        QCOMPARE(preview.sharedInput(), 4);
        QCOMPARE(preview.sharedName(), QStringLiteral("Câmera Púlpito"));
        QTest::qWait(WaitMs);
        QVERIFY(engine.draftPreviews.isEmpty());

        preview.show(cameraDraft(QStringLiteral("cam-2"))); // outra câmera, livre: abre
        QTRY_COMPARE(preview.status(), DraftPreviewController::Showing);
        QCOMPARE(preview.sharedInput(), int(NoInput));
        QCOMPARE(engine.draftPreviews.size(), 1);

        preview.show(cameraDraft(QStringLiteral("cam-1"))); // volta para a do púlpito: solta a outra
        QCOMPARE(engine.draftClears, 1);
        QCOMPARE(preview.status(), DraftPreviewController::Sharing);
    }

    void feedFollowsTheKindOfTheDraft()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        QSignalSpy changed(&preview, &DraftPreviewController::statusChanged);
        preview.show(cameraDraft(QString()));
        QCOMPARE(preview.feed(), DraftPreviewController::CaptureFeed);
        preview.show(fileDraft(InputKind::Video, QString()));
        QCOMPARE(preview.feed(), DraftPreviewController::FileFeed);
        QVERIFY(preview.timeline());
        QCOMPARE(changed.count(), 1); // só o tipo mudou (os dois Empty), e o QML precisa saber
        preview.show(titleDraft(QString()));
        QCOMPARE(preview.feed(), DraftPreviewController::GeneratedFeed);
        QVERIFY(!preview.timeline());
    }

    void missingVideoUsesTheSameWarningAsAdding()
    {
        FakeEngine engine;
        engine.draftPreview = true;
        InputModel inputs;
        DraftPreviewController preview(&engine, &inputs, nullptr, DebounceMs);
        Input video;
        video.kind = InputKind::Video;
        video.name = QStringLiteral("Abertura");
        video.settings.insert(QStringLiteral("file"), m_dir.filePath(QStringLiteral("abertura.mp4")));
        preview.show(InputDraft::fromInput(video));
        QCOMPARE(preview.status(), DraftPreviewController::Problem);
        QCOMPARE(preview.problem(), InputDraft::validate(video));
    }

    void fakeEngineWithoutThumbnailsHasNoDraftFrame()
    {
        FakeEngine engine;
        ThumbnailHost host(&engine);
        QVERIFY(!host.availableFor(DraftThumbnailKey));
    }
};

QTEST_MAIN(TestDraftPreview)
#include "tst_draftpreview.moc"
