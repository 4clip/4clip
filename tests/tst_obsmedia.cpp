#include "ObsEngine.h"

#include <QElapsedTimer>
#include <QStandardPaths>
#include <QTest>

#include <functional>
#include <memory>

using namespace fourclip;

// Mídia de um input Vídeo com a libobs de verdade (só no build com FOURCLIP_WITH_LIBOBS): o
// "Repetir" muda na mesma fonte, sem recomeçar o vídeo no ar. Sem a libobs iniciando nesta
// máquina, o teste é pulado.
class TestObsMedia : public QObject
{
    Q_OBJECT

private:
    static constexpr InputId VideoId = 1;
    static constexpr int TimeoutMs = 6000;
    static constexpr int VideoMs = 2000; // tests/fixtures/azul-com-som.mp4

    struct Report
    {
        int positionMs = 0;
        MediaState state = MediaState::None;
    };

    std::unique_ptr<ObsEngine> engine;
    Report last;
    bool ended = false; // algum aviso Ended desde o último clear

    static Input videoInput()
    {
        Input input;
        input.id = VideoId;
        input.name = QStringLiteral("Abertura");
        input.kind = InputKind::Video;
        input.settings.insert(QStringLiteral("file"), QStringLiteral(FOURCLIP_TEST_FIXTURES "/azul-com-som.mp4"));
        input.settings.insert(QStringLiteral("loop"), false);
        return input;
    }

    bool waitFor(const std::function<bool()> &done, int timeoutMs = TimeoutMs)
    {
        QElapsedTimer clock;
        clock.start();
        while (!done() && clock.elapsed() < timeoutMs)
            QTest::qWait(20);
        return done();
    }

    // Tocando no começo do vídeo, longe do fim (o laço não confunde a comparação).
    bool waitForEarlyPlayback()
    {
        return waitFor([this] {
            return last.state == MediaState::Playing && last.positionMs >= 300 && last.positionMs <= VideoMs / 2;
        });
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QString error;
        engine = ObsEngine::create(&error);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        connect(engine.get(), &Engine::mediaStatusChanged, this, [this](int input, int positionMs, int, int state) {
            if (input != VideoId)
                return;
            last = {positionMs, MediaState(state)};
            ended = ended || last.state == MediaState::Ended;
        });
        Project project;
        project.name = QStringLiteral("Teste");
        project.inputs = {videoInput()};
        project.program = VideoId;
        engine->loadProject(project);
        engine->setProgramSource(VideoId);
    }

    void cleanupTestCase() { engine.reset(); }

    // Sem repetir, o vídeo de 2 s chega ao fim.
    void withoutLoopTheVideoEnds()
    {
        QVERIFY(waitFor([this] { return ended; }));
    }

    void turningLoopOnKeepsThePositionAndPlaysPastTheEnd()
    {
        engine->mediaCommand(VideoId, MediaCommand::Restart);
        QVERIFY(waitForEarlyPlayback());
        const int before = last.positionMs;
        engine->setMediaLooping(VideoId, true);
        QTest::qWait(250);
        QVERIFY2(last.positionMs >= before, qPrintable(QStringLiteral("%1 -> %2").arg(before).arg(last.positionMs)));

        ended = false;
        QTest::qWait(VideoMs + 500); // passa do fim pelo menos uma vez
        QVERIFY(!ended);
        QCOMPARE(last.state, MediaState::Playing);
    }

    void turningLoopOffLetsTheVideoEnd()
    {
        QVERIFY(waitForEarlyPlayback());
        const int before = last.positionMs;
        ended = false;
        engine->setMediaLooping(VideoId, false);
        QTest::qWait(250);
        QVERIFY(last.positionMs >= before); // não recomeçou
        QVERIFY(waitFor([this] { return ended; }));
    }

    void unknownInputIsIgnored() { engine->setMediaLooping(99, true); }
};

QTEST_MAIN(TestObsMedia)
#include "tst_obsmedia.moc"
