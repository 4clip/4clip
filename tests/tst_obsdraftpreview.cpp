#include "ObsDisplays.h"
#include "ObsDraftPreview.h"
#include "ObsEngine.h"
#include "ObsSourceFactory.h"

#include <QElapsedTimer>
#include <QImage>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <functional>
#include <memory>

using namespace fourclip;

// Prévia do "Adicionar input" com a libobs de verdade (só no build com FOURCLIP_WITH_LIBOBS; .app com
// a libobs dentro, como o tst_obscaptures): o rascunho aparece na miniatura da prévia, feito pela
// mesma fábrica de fontes, sem mexer no program; ao limpar, a prévia fica preta. Sem a libobs
// iniciando nesta máquina, o teste é pulado.
class TestObsDraftPreview : public QObject
{
    Q_OBJECT

private:
    static constexpr int FrameTimeoutMs = 5000;

    QTemporaryDir dir;
    std::unique_ptr<ObsEngine> engine;

    QString picture(const QString &name, QColor color) const
    {
        QImage image(320, 180, QImage::Format_RGB32);
        image.fill(color);
        const QString path = dir.filePath(name);
        image.save(path);
        return path;
    }

    static Input imageInput(InputId id, const QString &file)
    {
        Input input;
        input.id = id;
        input.name = QStringLiteral("Imagem");
        input.kind = InputKind::Image;
        input.settings.insert(QStringLiteral("file"), file);
        input.settings.insert(QStringLiteral("fit"), QStringLiteral("fill"));
        return input;
    }

    // Vídeo azul de 2 s com uma faixa de som (tests/fixtures).
    static QString blueVideo() { return QStringLiteral(FOURCLIP_TEST_FIXTURES "/azul-com-som.mp4"); }

    static Input videoInput(const QString &file)
    {
        Input input;
        input.kind = InputKind::Video;
        input.settings.insert(QStringLiteral("file"), file);
        return input;
    }

    static Input listInput(const QString &file)
    {
        Input input;
        input.kind = InputKind::List;
        input.settings.insert(QStringLiteral("items"), QVariantList{QVariantMap{{QStringLiteral("file"), file}}});
        return input;
    }

    struct AudioCheck
    {
        int sources = 0;
        int audible = 0; // com som ligado ou monitoramento
    };

    static void checkAudio(obs_source_t *, obs_source_t *child, void *param)
    {
        if (!(obs_source_get_output_flags(child) & OBS_SOURCE_AUDIO))
            return;
        auto *check = static_cast<AudioCheck *>(param);
        ++check->sources;
        if (!obs_source_muted(child) || obs_source_get_monitoring_enabled(child))
            ++check->audible;
    }

    static bool onAnOutputChannel(obs_source_t *source)
    {
        for (uint32_t channel = 0; channel < MAX_CHANNELS; ++channel) {
            OBSSourceAutoRelease output = obs_get_output_source(channel);
            if (output == source)
                return true;
        }
        return false;
    }

    static QColor centerOf(const QImage &image) { return image.pixelColor(image.width() / 2, image.height() / 2); }

    // Espera um quadro da chave cujo centro satisfaz `wanted`; devolve o último centro visto.
    QColor waitForCenter(int key, const std::function<bool(QColor)> &wanted)
    {
        QColor last;
        bool found = false;
        const QMetaObject::Connection connection =
            connect(engine.get(), &Engine::thumbnailReady, this, [&](int frameKey, const QImage &image) {
                if (frameKey != key || image.isNull())
                    return;
                last = centerOf(image);
                found = found || wanted(last);
            });
        QElapsedTimer clock;
        clock.start();
        while (!found && clock.elapsed() < FrameTimeoutMs)
            QTest::qWait(50);
        disconnect(connection);
        return last;
    }

    // Espera o motor informar a mídia da prévia (DraftThumbnailKey) no estado `wanted`.
    bool waitForDraftMedia(MediaState wanted)
    {
        bool found = false;
        const QMetaObject::Connection connection =
            connect(engine.get(), &Engine::mediaStatusChanged, this, [&](int input, int, int, int state) {
                found = found || (input == DraftThumbnailKey && MediaState(state) == wanted);
            });
        QElapsedTimer clock;
        clock.start();
        while (!found && clock.elapsed() < FrameTimeoutMs)
            QTest::qWait(50);
        disconnect(connection);
        return found;
    }

    // Espera um aviso da prévia pausada perto do início (depois de seekMedia 0).
    bool waitForDraftPausedNearStart()
    {
        constexpr int NearStartMs = 300;
        bool found = false;
        const QMetaObject::Connection connection = connect(
            engine.get(), &Engine::mediaStatusChanged, this, [&](int input, int positionMs, int, int state) {
                found = found
                        || (input == DraftThumbnailKey && MediaState(state) == MediaState::Paused
                            && positionMs < NearStartMs);
            });
        QElapsedTimer clock;
        clock.start();
        while (!found && clock.elapsed() < FrameTimeoutMs)
            QTest::qWait(50);
        disconnect(connection);
        return found;
    }

    static bool isBlue(QColor color) { return color.blue() > 150 && color.red() < 80; }
    static bool isRed(QColor color) { return color.red() > 150 && color.blue() < 80; }
    static bool isBlack(QColor color) { return color.red() < 20 && color.green() < 20 && color.blue() < 20; }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(dir.isValid());
        QString error;
        engine = ObsEngine::create(&error);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        Project project;
        project.name = QStringLiteral("Teste");
        project.inputs = {imageInput(1, picture(QStringLiteral("vermelho.png"), QColor(220, 30, 30)))};
        project.program = 1;
        engine->loadProject(project);
        engine->setProgramSource(1);
        engine->setThumbnailKeys({DraftThumbnailKey, ProgramThumbnailKey});
    }

    void cleanupTestCase() { engine.reset(); }

    void draftImageAppearsOnlyInTheDraftFrame()
    {
        engine->setDraftPreview(imageInput(NoInput, picture(QStringLiteral("azul.png"), QColor(30, 60, 220))));
        const QColor draft = waitForCenter(DraftThumbnailKey, isBlue);
        QVERIFY2(isBlue(draft), qPrintable(draft.name()));
        const QColor program = waitForCenter(ProgramThumbnailKey, isRed);
        QVERIFY2(isRed(program), qPrintable(program.name())); // o rascunho não vai ao ar
    }

    void newDraftReplacesTheOldOne()
    {
        engine->setDraftPreview(imageInput(NoInput, picture(QStringLiteral("verde.png"), QColor(30, 200, 60))));
        const auto isGreen = [](QColor color) { return color.green() > 150 && color.blue() < 120; };
        const QColor draft = waitForCenter(DraftThumbnailKey, isGreen);
        QVERIFY2(isGreen(draft), qPrintable(draft.name()));
    }

    void titleDraftUsesTheSameSourceFactory()
    {
        Input title;
        title.kind = InputKind::Title;
        title.slide = {QStringLiteral("Bem-vindos"), QStringLiteral("Evento de domingo")};
        engine->setDraftPreview(title);
        const auto notBlack = [](QColor color) { return !isBlack(color); };
        // O título tem fundo próprio (não é a imagem verde anterior nem preto).
        const QColor draft = waitForCenter(DraftThumbnailKey, [&](QColor color) {
            return notBlack(color) && !(color.green() > 150 && color.blue() < 120);
        });
        QVERIFY2(notBlack(draft), qPrintable(draft.name()));
    }

    // Falhava antes do inc_showing: o ffmpeg_source só toca se a cena estiver "showing".
    void videoDraftPlays()
    {
        engine->setDraftPreview(videoInput(blueVideo()));
        const QColor draft = waitForCenter(DraftThumbnailKey, isBlue);
        QVERIFY2(isBlue(draft), qPrintable(draft.name()));
        const QColor program = waitForCenter(ProgramThumbnailKey, isRed);
        QVERIFY2(isRed(program), qPrintable(program.name()));
    }

    // Controles do vídeo do AddVideo: agem na mídia da prévia, que fica "showing" sem ficar
    // ativa; o program não muda. Voltar ao início com o vídeo pausado (DraftMediaTransport::
    // restart) leva a posição ao começo e o deixa pausado. Ao soltar a prévia, o motor avisa
    // "sem mídia".
    void videoDraftPausesAndRestartsOnlyThePreview()
    {
        engine->setDraftPreview(videoInput(blueVideo()));
        QVERIFY(waitForDraftMedia(MediaState::Playing));
        QTest::qWait(700); // sai do começo, para o "voltar" ter o que mostrar
        engine->mediaCommand(DraftThumbnailKey, MediaCommand::PlayPause);
        QVERIFY(waitForDraftMedia(MediaState::Paused));
        engine->seekMedia(DraftThumbnailKey, 0);
        QVERIFY2(waitForDraftPausedNearStart(), "a prévia não voltou ao início pausada");
        engine->mediaCommand(DraftThumbnailKey, MediaCommand::PlayPause);
        QVERIFY(waitForDraftMedia(MediaState::Playing));
        const QColor program = waitForCenter(ProgramThumbnailKey, isRed);
        QVERIFY2(isRed(program), qPrintable(program.name()));

        engine->clearDraftPreview();
        QVERIFY(waitForDraftMedia(MediaState::None));
        engine->mediaCommand(DraftThumbnailKey, MediaCommand::PlayPause); // sem prévia: nada
    }

    void listDraftPlaysItsVideoItem()
    {
        engine->clearDraftPreview();
        QVERIFY(isBlack(waitForCenter(DraftThumbnailKey, isBlack)));
        engine->setDraftPreview(listInput(blueVideo()));
        const QColor draft = waitForCenter(DraftThumbnailKey, isBlue);
        QVERIFY2(isBlue(draft), qPrintable(draft.name()));
    }

    // Uma ObsDraftPreview à parte (mesma libobs) para olhar a cena: mostrada, mas nunca ativa,
    // fora de todo canal de saída e com toda fonte de áudio muda e sem monitoramento.
    void draftSceneIsShownButSilentAndOffAir()
    {
        auto factory = std::make_unique<ObsSourceFactory>();
        ObsDisplays displays;
        ObsDraftPreview preview(factory, displays);
        preview.show(videoInput(blueVideo()), VideoFormat{});
        obs_source_t *scene = preview.source();
        QVERIFY(scene);
        QVERIFY(obs_source_showing(scene));
        QVERIFY(!obs_source_active(scene));
        QVERIFY(!onAnOutputChannel(scene));

        AudioCheck check;
        obs_source_enum_full_tree(scene, checkAudio, &check);
        QVERIFY(check.sources > 0);
        QCOMPARE(check.audible, 0);

        preview.clear();
        QVERIFY(!preview.source());
    }

    void clearLeavesTheDraftBlack()
    {
        engine->clearDraftPreview();
        const QColor draft = waitForCenter(DraftThumbnailKey, isBlack);
        QVERIFY2(isBlack(draft), qPrintable(draft.name()));
        const QColor program = waitForCenter(ProgramThumbnailKey, isRed);
        QVERIFY2(isRed(program), qPrintable(program.name()));
    }
};

QTEST_MAIN(TestObsDraftPreview)
#include "tst_obsdraftpreview.moc"
