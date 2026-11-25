#include "DraftPreviewController.h"
#include "FakeEngine.h"
#include "InputModel.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Controles do vídeo na prévia do "Adicionar input" (AddVideo, DraftMediaTransport): tocar/pausar
// e voltar ao início agem só na mídia do rascunho (DraftThumbnailKey), com a prévia na tela e a
// mídia já informada pelo motor.
class TestDraftMedia : public QObject
{
    Q_OBJECT

private:
    static constexpr int DebounceMs = 10;
    static constexpr int ProjectVideo = 1;

    using Commands = QList<QPair<InputId, MediaCommand>>;

    QTemporaryDir m_dir;
    FakeEngine *m_engine = nullptr;
    InputModel *m_inputs = nullptr;
    DraftPreviewController *m_preview = nullptr;

    QString videoFile(const QString &name)
    {
        const QString path = m_dir.filePath(name);
        QFile file(path);
        if (file.open(QIODevice::WriteOnly))
            file.write("fake"); // o FakeEngine não abre: basta o arquivo existir
        return path;
    }

    QVariantMap videoDraft(const QString &name = QStringLiteral("abertura.mp4"))
    {
        return {{QStringLiteral("kind"), int(InputKind::Video)},
                {QStringLiteral("settings"), QVariantMap{{QStringLiteral("file"), videoFile(name)}}}};
    }

    static QVariantMap titleDraft()
    {
        return {{QStringLiteral("kind"), int(InputKind::Title)},
                {QStringLiteral("slideText"), QStringLiteral("Avisos")}};
    }

    void report(int input, int positionMs, int durationMs, MediaState state)
    {
        emit m_engine->mediaStatusChanged(input, positionMs, durationMs, int(state));
    }

    DraftMediaTransport *media() const { return m_preview->media(); }

    void showVideo()
    {
        m_preview->show(videoDraft());
        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Showing);
    }

private slots:
    void initTestCase() { QVERIFY(m_dir.isValid()); }

    void init()
    {
        m_engine = new FakeEngine;
        m_engine->draftPreview = true;
        m_inputs = new InputModel;
        m_preview = new DraftPreviewController(m_engine, m_inputs, nullptr, DebounceMs);
    }

    void cleanup()
    {
        delete m_preview;
        delete m_inputs;
        delete m_engine;
    }

    void controlsWaitForTheEngineToReportTheMedia()
    {
        showVideo();
        QVERIFY(!media()->ready());
        media()->playPause();
        media()->restart();
        QVERIFY(m_engine->mediaCommands.isEmpty());
        QVERIFY(m_engine->seeks.isEmpty());
    }

    void playPauseActsOnlyOnTheDraft()
    {
        showVideo();
        report(DraftThumbnailKey, 5000, 18000, MediaState::Playing);
        QVERIFY(media()->ready());
        QVERIFY(media()->playing());

        media()->playPause();
        QCOMPARE(m_engine->mediaCommands, (Commands{{DraftThumbnailKey, MediaCommand::PlayPause}}));
    }

    // AddVideo: o rewind volta ao início e deixa pausado (não recomeça a tocar sozinho).
    void restartGoesToTheStartAndPauses()
    {
        showVideo();
        report(DraftThumbnailKey, 5000, 18000, MediaState::Playing);
        media()->restart();
        QCOMPARE(m_engine->mediaCommands, (Commands{{DraftThumbnailKey, MediaCommand::PlayPause}}));
        QCOMPARE(m_engine->seeks, (QList<QPair<InputId, int>>{{DraftThumbnailKey, 0}}));
    }

    void restartWhilePausedOnlySeeks()
    {
        showVideo();
        report(DraftThumbnailKey, 5000, 18000, MediaState::Paused);
        media()->restart();
        QVERIFY(m_engine->mediaCommands.isEmpty());
        QCOMPARE(m_engine->seeks, (QList<QPair<InputId, int>>{{DraftThumbnailKey, 0}}));
    }

    void showsPositionAndDuration()
    {
        showVideo();
        report(DraftThumbnailKey, 4500, 18000, MediaState::Paused);
        QVERIFY(!media()->playing());
        QCOMPARE(media()->elapsedText(), QStringLiteral("0:04"));
        QCOMPARE(media()->durationText(), QStringLiteral("0:18"));
        QCOMPARE(media()->progress(), 0.25);

        report(DraftThumbnailKey, 0, 0, MediaState::Playing); // duração ainda desconhecida
        QCOMPARE(media()->progress(), 0.0);
        QVERIFY(media()->elapsedText().isEmpty());
        QVERIFY(media()->durationText().isEmpty());
    }

    void projectMediaDoesNotReachTheDraft()
    {
        showVideo();
        report(ProjectVideo, 1000, 20000, MediaState::Playing);
        QVERIFY(!media()->ready());
    }

    void notifiesOnlyWhenTheMediaChanges()
    {
        showVideo();
        QSignalSpy changed(media(), &DraftMediaTransport::changed);
        report(DraftThumbnailKey, 1000, 18000, MediaState::Playing);
        report(DraftThumbnailKey, 1000, 18000, MediaState::Playing);
        QCOMPARE(changed.count(), 1);
        report(DraftThumbnailKey, 1200, 18000, MediaState::Playing);
        QCOMPARE(changed.count(), 2);
    }

    void draftWithoutTimelineIgnoresTheControls()
    {
        m_preview->show(titleDraft());
        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Showing);
        report(DraftThumbnailKey, 1000, 18000, MediaState::Playing);
        QVERIFY(!media()->ready());
        media()->playPause();
        QVERIFY(m_engine->mediaCommands.isEmpty());
    }

    void clearForgetsTheMediaAndIgnoresLateReports()
    {
        showVideo();
        report(DraftThumbnailKey, 1000, 18000, MediaState::Playing);
        QSignalSpy changed(media(), &DraftMediaTransport::changed);
        m_preview->clear();
        QCOMPARE(changed.count(), 1);
        QVERIFY(!media()->ready());

        report(DraftThumbnailKey, 2000, 18000, MediaState::Playing); // chegou depois de soltar
        m_preview->show(videoDraft());
        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Showing);
        QVERIFY(!media()->ready());
        media()->playPause();
        QVERIFY(m_engine->mediaCommands.isEmpty());
    }

    // Trocar o arquivo: até o motor informar a mídia nova, os controles ficam desligados (o
    // tempo do vídeo anterior não vale), inclusive durante o debounce.
    void newSourceStartsWithoutMedia()
    {
        showVideo();
        report(DraftThumbnailKey, 9000, 18000, MediaState::Playing);
        m_preview->show(videoDraft(QStringLiteral("encerramento.mp4")));
        QCOMPARE(m_preview->status(), DraftPreviewController::Pending);
        QVERIFY(!media()->ready());
        media()->playPause();
        QTRY_COMPARE(m_preview->status(), DraftPreviewController::Showing);
        QVERIFY(!media()->ready());
        QVERIFY(m_engine->mediaCommands.isEmpty());

        report(DraftThumbnailKey, 0, 30000, MediaState::Playing);
        QCOMPARE(media()->durationText(), QStringLiteral("0:30"));
    }
};

QTEST_MAIN(TestDraftMedia)
#include "tst_draftmedia.moc"
