#include "ObsEngine.h"

#include <QColor>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

#include <obs.h>

using namespace fourclip;

// MultiCorder de input só de áudio com a libobs de verdade (só no build com FOURCLIP_WITH_LIBOBS): o
// som da fonte de mídia vai para um WAV PCM 24 bits estéreo, no tempo dos outros ISOs, e
// continua quando o input é editado. Sem a libobs iniciando nesta máquina, o teste é pulado.
class TestObsAudioIso : public QObject
{
    Q_OBJECT

private:
    static constexpr InputId ImageId = 1;
    static constexpr InputId TitleId = 2;
    static constexpr InputId SoundId = 3;
    static constexpr int RecordMs = 2500;
    static constexpr int StopTimeoutMs = 15000;
    static constexpr qint64 MinimumBytes = 10 * 1024;
    static constexpr int HeaderBytes = 44;
    static constexpr int BytesPerFrame = 6; // 24 bits × 2 canais

    QTemporaryDir dir;
    std::unique_ptr<ObsEngine> engine;
    const OutputEncoding encoding{RecordingTarget::Codec::H264, 4000, 160, AudioMixes::Master};

    Input imageInput() const
    {
        const QString png = dir.filePath(QStringLiteral("azul.png"));
        if (!QFileInfo::exists(png)) {
            QImage picture(320, 180, QImage::Format_RGB32);
            picture.fill(QColor(30, 90, 200));
            picture.save(png);
        }
        Input image;
        image.id = ImageId;
        image.name = QStringLiteral("Imagem");
        image.kind = InputKind::Image;
        image.settings.insert(QStringLiteral("file"), png);
        return image;
    }

    static Input titleInput()
    {
        Input title;
        title.id = TitleId;
        title.name = QStringLiteral("Título");
        title.kind = InputKind::Title;
        title.slide = {QStringLiteral("Bem-vindos"), QStringLiteral("Teste do WAV")};
        return title;
    }

    // O vídeo da pasta fixtures tem som; o motor grava o WAV pelo `content` do alvo.
    static Input soundInput()
    {
        Input sound;
        sound.id = SoundId;
        sound.name = QStringLiteral("Som");
        sound.kind = InputKind::Video;
        sound.settings.insert(QStringLiteral("file"), QStringLiteral(FOURCLIP_TEST_FIXTURES "/azul-com-som.mp4"));
        sound.settings.insert(QStringLiteral("loop"), true);
        return sound;
    }

    Project project() const
    {
        Project result;
        result.name = QStringLiteral("Teste");
        result.inputs = {imageInput(), titleInput(), soundInput()};
        result.program = SoundId; // a mídia toca no ar (restart_on_activate)
        return result;
    }

    static qint64 sizeOf(const QString &path) { return QFileInfo(path).size(); }

    static QByteArray contents(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    static quint32 le32(const QByteArray &bytes, int offset)
    {
        quint32 value = 0;
        for (int i = 3; i >= 0; --i)
            value = (value << 8) | quint8(bytes.at(offset + i));
        return value;
    }

    static quint16 le16(const QByteArray &bytes, int offset)
    {
        return quint16(quint8(bytes.at(offset)) | (quint8(bytes.at(offset + 1)) << 8));
    }

    // Cabeçalho coerente com o tamanho do arquivo e com o formato do motor.
    static void verifyHeader(const QByteArray &bytes)
    {
        QVERIFY(bytes.size() >= HeaderBytes);
        QCOMPARE(bytes.left(4), QByteArray("RIFF"));
        QCOMPARE(bytes.mid(8, 4), QByteArray("WAVE"));
        obs_audio_info audio{};
        QVERIFY(obs_get_audio_info(&audio));
        QCOMPARE(le16(bytes, 22), quint16(2));
        QCOMPARE(le32(bytes, 24), quint32(audio.samples_per_sec));
        QCOMPARE(le16(bytes, 34), quint16(24));
        QCOMPARE(le32(bytes, 40), quint32(bytes.size() - HeaderBytes));
        QCOMPARE(le32(bytes, 4), quint32(bytes.size() - 8));
    }

    static bool hasSound(const QByteArray &bytes)
    {
        for (qsizetype i = HeaderBytes; i < bytes.size(); ++i) {
            if (bytes.at(i) != '\0')
                return true;
        }
        return false;
    }

    void stopAndWait(QSignalSpy &state)
    {
        engine->stopIsoRecording();
        QTRY_VERIFY_WITH_TIMEOUT(!state.isEmpty() && !state.last().first().toBool(), StopTimeoutMs);
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(dir.isValid());
        dir.setAutoRemove(!qEnvironmentVariableIsSet("FOURCLIP_KEEP_TEST_FILES"));
        qInfo() << "Arquivos em" << dir.path();
        QString error;
        engine = ObsEngine::create(&error);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
    }

    void init()
    {
        engine->loadProject(project());
        engine->setProgramSource(SoundId);
    }

    void cleanupTestCase() { engine.reset(); }

    void audioOnlyInputWritesAWav()
    {
        const QList<IsoTarget> targets{
            {ImageId, dir.filePath(QStringLiteral("imagem.mp4")), IsoContent::Picture},
            {SoundId, dir.filePath(QStringLiteral("som.wav")), IsoContent::AudioOnly}};
        QSignalSpy state(engine.get(), &Engine::isoRecordingStateChanged);
        QSignalSpy failed(engine.get(), &Engine::isoRecordingFailed);
        engine->startIsoRecording(targets, encoding);
        QCOMPARE(state.size(), 1);
        QVERIFY(state.first().first().toBool());
        QTest::qWait(RecordMs);
        stopAndWait(state);
        QCOMPARE(failed.size(), 0);

        const QByteArray wav = contents(targets.at(1).path);
        verifyHeader(wav);
        obs_audio_info audio{};
        obs_get_audio_info(&audio);
        const double minimumSeconds = RecordMs / 1000.0 - 0.5; // o silêncio acompanha o relógio
        QVERIFY(wav.size() - HeaderBytes >= qsizetype(minimumSeconds * audio.samples_per_sec * BytesPerFrame));
        QVERIFY(hasSound(wav));
        QVERIFY(sizeOf(targets.at(0).path) > MinimumBytes);
    }

    // O Título não tem fonte de mídia: só ele falha; a imagem continua gravando.
    void audioOnlyWithoutMediaFailsAlone()
    {
        const QList<IsoTarget> targets{
            {ImageId, dir.filePath(QStringLiteral("sozinha.mp4")), IsoContent::Picture},
            {TitleId, dir.filePath(QStringLiteral("titulo.wav")), IsoContent::AudioOnly}};
        QSignalSpy state(engine.get(), &Engine::isoRecordingStateChanged);
        QSignalSpy failed(engine.get(), &Engine::isoRecordingFailed);
        engine->startIsoRecording(targets, encoding);
        QCOMPARE(failed.size(), 1);
        QCOMPARE(failed.first().first().toInt(), TitleId);
        QVERIFY(state.first().first().toBool());
        QTest::qWait(1000);
        stopAndWait(state);
        QVERIFY(!QFileInfo::exists(targets.at(1).path));
        QVERIFY(sizeOf(targets.at(0).path) > MinimumBytes);
    }

    // Só WAV: o MultiCorder para na hora, sem esperar saída da libobs.
    void wavOnlyStopsAtOnce()
    {
        const QList<IsoTarget> targets{{SoundId, dir.filePath(QStringLiteral("so-wav.wav")), IsoContent::AudioOnly}};
        QSignalSpy state(engine.get(), &Engine::isoRecordingStateChanged);
        engine->startIsoRecording(targets, encoding);
        QCOMPARE(state.size(), 1);
        QTest::qWait(1000);
        engine->stopIsoRecording();
        QCOMPARE(state.size(), 2);
        QVERIFY(!state.last().first().toBool());
        verifyHeader(contents(targets.first().path));
    }

    // Editar o input refaz a fonte: o WAV passa para a nova e continua crescendo, sem falha.
    void editingTheAudioInputKeepsTheWavGrowing()
    {
        const QList<IsoTarget> targets{{SoundId, dir.filePath(QStringLiteral("editado.wav")), IsoContent::AudioOnly}};
        QSignalSpy state(engine.get(), &Engine::isoRecordingStateChanged);
        QSignalSpy failed(engine.get(), &Engine::isoRecordingFailed);
        engine->startIsoRecording(targets, encoding);
        QTest::qWait(1000);
        Input edited = soundInput();
        edited.name = QStringLiteral("Som editado");
        engine->updateInput(edited);
        engine->setProgramSource(SoundId);
        QTest::qWait(500);
        const qint64 before = sizeOf(targets.first().path);
        QTest::qWait(1500);
        QVERIFY(sizeOf(targets.first().path) > before);
        stopAndWait(state);
        QCOMPARE(failed.size(), 0);
        const QByteArray wav = contents(targets.first().path);
        verifyHeader(wav);
        QVERIFY(hasSound(wav));
    }

    // Apagar o input fecha o WAV dele com o cabeçalho certo; era o único arquivo, então para.
    void removingTheAudioInputClosesTheWav()
    {
        const QList<IsoTarget> targets{{SoundId, dir.filePath(QStringLiteral("apagado.wav")), IsoContent::AudioOnly}};
        QSignalSpy state(engine.get(), &Engine::isoRecordingStateChanged);
        QSignalSpy failed(engine.get(), &Engine::isoRecordingFailed);
        engine->startIsoRecording(targets, encoding);
        QTest::qWait(1000);
        engine->removeInput(SoundId);
        QCOMPARE(failed.size(), 1);
        QCOMPARE(failed.first().first().toInt(), SoundId);
        QCOMPARE(state.size(), 2);
        QVERIFY(!state.last().first().toBool());
        const qint64 closed = sizeOf(targets.first().path);
        QTest::qWait(500);
        QCOMPARE(sizeOf(targets.first().path), closed);
        verifyHeader(contents(targets.first().path));
    }

    // Outro preset: os ISOs fecham na hora, o WAV também.
    void openingAnotherPresetClosesTheWav()
    {
        const QList<IsoTarget> targets{{SoundId, dir.filePath(QStringLiteral("outro-preset.wav")), IsoContent::AudioOnly}};
        QSignalSpy state(engine.get(), &Engine::isoRecordingStateChanged);
        engine->startIsoRecording(targets, encoding);
        QTest::qWait(1000);
        Project other = project();
        other.inputs = {imageInput()};
        other.program = ImageId;
        engine->loadProject(other);
        QCOMPARE(state.size(), 2);
        QVERIFY(!state.last().first().toBool());
        verifyHeader(contents(targets.first().path));
    }
};

QTEST_MAIN(TestObsAudioIso)
#include "tst_obsaudioiso.moc"
