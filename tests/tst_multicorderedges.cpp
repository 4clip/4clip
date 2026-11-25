#include "FakeEngine.h"
#include "InputModel.h"
#include "MemorySecretStore.h"
#include "MultiCorderController.h"
#include "OutputController.h"
#include "RecordingController.h"
#include "SimulatedEngine.h"
#include "StreamingController.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// MultiCorder (ISO), casos de borda das regras: inputs com o mesmo nome, input marcado que
// muda ou some, outro preset aberto, falha do motor no REC, avisos da lista e o contrato do
// motor simulado. Os casos principais ficam em tst_multicorder.
class TestMultiCorderEdges : public QObject
{
    Q_OBJECT

private:
    const QDateTime when{QDate(2026, 11, 16), QTime(18, 2, 35)};
    QTemporaryDir dir;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    MultiCorderController *multiCorder = nullptr;

    static Input input(InputId id, const QString &name, InputKind::Value kind, const QString &file = {})
    {
        Input result;
        result.id = id;
        result.name = name;
        result.kind = kind;
        result.detail = InputKind::displayName(kind);
        if (!file.isEmpty())
            result.settings.insert(QStringLiteral("file"), file);
        return result;
    }

    static QList<Input> someInputs()
    {
        return {input(1, QStringLiteral("Câmera Púlpito"), InputKind::Camera),
                input(2, QStringLiteral("Câmera 1/2: Geral"), InputKind::Camera),
                input(3, QStringLiteral("Mesa de som"), InputKind::Video, QStringLiteral("/m/som.wav")),
                input(4, QStringLiteral("Slides"), InputKind::Slides, QStringLiteral("/m/slides.pdf"))};
    }

    void mark(std::initializer_list<InputId> ids)
    {
        for (InputId id : ids)
            multiCorder->setMarked(id, true);
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(someInputs());
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, [this] { return when; },
                                            keepChosenMix, this);
        recording->update({{QStringLiteral("folder"), dir.path()}});
        output = new OutputController(engine, streaming, recording, this);
        multiCorder = new MultiCorderController({engine, inputs, recording, output}, this);
    }

    void cleanup()
    {
        delete multiCorder;
        delete output;
        delete recording;
        delete streaming;
        delete inputs;
        delete engine;
        for (const QString &file : QDir(dir.path()).entryList(QDir::Files))
            QFile::remove(dir.filePath(file));
    }

    // Mesmo nome (ou igual depois da limpeza) não divide o arquivo: o segundo ganha " (2)".
    void inputsWithTheSameNameGetDifferentFiles()
    {
        QList<Input> list = someInputs();
        list.append(input(5, QStringLiteral("Câmera 1 2 Geral"), InputKind::Camera));
        inputs->setInputs(list);
        mark({2, 5});
        multiCorder->start();
        const QList<IsoTarget> files = engine->isoStarts.first().first;
        QCOMPARE(QFileInfo(files.at(0).path).fileName(), QStringLiteral("Evento_2026-11-16_18-02-35_Câmera 1 2 Geral.mp4"));
        QCOMPARE(QFileInfo(files.at(1).path).fileName(),
                 QStringLiteral("Evento_2026-11-16_18-02-35_Câmera 1 2 Geral (2).mp4"));
    }

    void inputsWithTheSameNameAndACounterGetTheNextNumber()
    {
        QList<Input> list = someInputs();
        list.append(input(5, QStringLiteral("Câmera Púlpito"), InputKind::Camera));
        inputs->setInputs(list);
        recording->update({{QStringLiteral("namePattern"), QStringLiteral("{input}_{contador}")}});
        mark({1, 5});
        multiCorder->start();
        const QList<IsoTarget> files = engine->isoStarts.first().first;
        QCOMPARE(QFileInfo(files.at(0).path).fileName(), QStringLiteral("Câmera Púlpito_001.mp4"));
        QCOMPARE(QFileInfo(files.at(1).path).fileName(), QStringLiteral("Câmera Púlpito_002.mp4"));
    }

    // O motor recusou o MultiCorder que o REC pediu; depois o operador liga à mão: parar o REC
    // não desliga o que foi ligado à mão.
    void handStartAfterARefusedRecordStartSurvivesStopRecording()
    {
        mark({1});
        engine->acceptOutputs = false;
        output->toggleRecording();
        emit engine->recordingStateChanged(true);
        emit engine->isoRecordingStateChanged(false);
        QVERIFY(!multiCorder->active());
        engine->acceptOutputs = true;
        multiCorder->start();
        QVERIFY(multiCorder->active());
        output->toggleRecording();
        emit engine->recordingStateChanged(false);
        QVERIFY(!output->recording());
        QVERIFY(multiCorder->active());
        QCOMPARE(engine->isoStops, 0);
    }

    // Um Vídeo marcado que passa a tocar um arquivo de som continua marcado e passa a contar
    // como WAV nas contas de disco; a lista avisa uma vez.
    void markedInputThatBecomesAudioOnlyKeepsItsMarkAndRate()
    {
        QList<Input> list = someInputs();
        list.append(input(5, QStringLiteral("Vídeo"), InputKind::Video, QStringLiteral("/m/abertura.mp4")));
        inputs->setInputs(list);
        mark({1, 5});
        QCOMPARE(recording->isoGigabytesPerHour(), 2 * recording->isoGigabytesPerInput());
        Input audioOnly = list.last();
        audioOnly.settings.insert(QStringLiteral("file"), QStringLiteral("/m/hino.mp3"));
        QSignalSpy changed(multiCorder, &MultiCorderController::inputsChanged);
        inputs->replace(audioOnly);
        QCOMPARE(recording->settings().multiCorder.isoInputs, (QList<InputId>{1, 5}));
        QCOMPARE(multiCorder->markedCount(), 2);
        QCOMPARE(recording->isoGigabytesPerHour(), recording->isoGigabytesPerInput() + recording->wavGigabytesPerHour());
        QCOMPARE(changed.size(), 1);
        QVERIFY(multiCorder->inputs().at(4).toMap().value(QStringLiteral("audioOnly")).toBool());
    }

    // Cada linha traz o próprio GB/h (WAV ou MP4/MOV), e trocar a qualidade da ISO avisa a lista.
    void rowsCarryTheirOwnRate()
    {
        inputs->setInputs({input(1, QStringLiteral("Púlpito"), InputKind::Camera),
                           input(2, QStringLiteral("Hino"), InputKind::Video, QStringLiteral("/m/hino.mp3"))});
        const auto rate = [this](int row) {
            return multiCorder->inputs().at(row).toMap().value(QStringLiteral("gigabytesPerHour")).toDouble();
        };
        QCOMPARE(rate(1), RecordingSettings::wavGigabytesPerHour());
        QCOMPARE(rate(0), recording->isoGigabytesPerInput());
        const double before = rate(0);

        QSignalSpy changed(multiCorder, &MultiCorderController::inputsChanged);
        recording->update({{QStringLiteral("isoQuality"), QStringLiteral("proresProxy")}});
        QCOMPARE(changed.size(), 1);
        QVERIFY(rate(0) > before);
        QCOMPARE(rate(0), recording->isoGigabytesPerInput());
        QCOMPARE(rate(1), RecordingSettings::wavGigabytesPerHour());
    }

    // Câmera e som com o mesmo nome: a extensão já separa os arquivos, sem " (2)".
    void audioAndPictureInputsWithTheSameNameGetTheirOwnFiles()
    {
        inputs->setInputs({input(1, QStringLiteral("Púlpito"), InputKind::Camera),
                           input(2, QStringLiteral("Púlpito"), InputKind::Video, QStringLiteral("/m/pulpito.wav"))});
        mark({1, 2});
        multiCorder->start();
        const QList<IsoTarget> files = engine->isoStarts.first().first;
        QCOMPARE(QFileInfo(files.at(0).path).fileName(), QStringLiteral("Evento_2026-11-16_18-02-35_Púlpito.mp4"));
        QCOMPARE(QFileInfo(files.at(1).path).fileName(), QStringLiteral("Evento_2026-11-16_18-02-35_Púlpito.wav"));
    }

    void failureAfterTheInputIsGoneNamesTheRecordedInput()
    {
        mark({2});
        multiCorder->start();
        inputs->remove(2);
        inputs->append(input(2, QStringLiteral("Outro input"), InputKind::Camera)); // id reaproveitado
        QSignalSpy failed(multiCorder, &MultiCorderController::failed);
        emit engine->isoRecordingFailed(2, QStringLiteral("o input foi apagado"));
        QCOMPARE(failed.size(), 1);
        QVERIFY(failed.first().first().toString().contains(QStringLiteral("Câmera 1/2: Geral")));
    }

    void openingAnotherPresetStopsTheMultiCorder()
    {
        mark({1});
        multiCorder->start();
        inputs->setInputs({input(10, QStringLiteral("Câmera"), InputKind::Camera)});
        QCOMPARE(engine->isoStops, 1);
        QVERIFY(!multiCorder->active());
    }

    // NOTIFY só quando a lista muda: refresh do disco, pasta ou nome não mexem nela; um input
    // marcado apagado avisa uma vez.
    void listIsNotifiedOnlyWhenItChanges()
    {
        mark({1});
        QSignalSpy changed(multiCorder, &MultiCorderController::inputsChanged);
        recording->refresh();
        recording->update({{QStringLiteral("namePattern"), QStringLiteral("{preset}")}});
        QCOMPARE(changed.size(), 0);
        inputs->remove(1);
        QCOMPARE(changed.size(), 1);
        inputs->remove(4);
        QCOMPARE(changed.size(), 2);
    }

    // As partes da gravação dividida usam o mesmo {contador} do primeiro arquivo.
    void splitPartsKeepTheCounterOfTheFirstFile()
    {
        recording->update({{QStringLiteral("namePattern"), QStringLiteral("{preset}_{contador}")},
                           {QStringLiteral("split"), QStringLiteral("time")}});
        QFile taken(dir.filePath(QStringLiteral("Evento_001.mp4")));
        QVERIFY(taken.open(QIODevice::WriteOnly));
        taken.close();
        QString error;
        const RecordingTarget target = recording->target(&error);
        QCOMPARE(QFileInfo(target.path).fileName(), QStringLiteral("Evento_002.mp4"));
        QCOMPARE(target.namePattern, QStringLiteral("Evento_002"));
    }

    // --- Motor simulado (mesmo contrato da libobs) ---

    void simulatedEngineClosesTheFileOfARemovedInput()
    {
        SimulatedEngine simulated;
        QSignalSpy state(&simulated, &Engine::isoRecordingStateChanged);
        QSignalSpy failed(&simulated, &Engine::isoRecordingFailed);
        simulated.startIsoRecording({{1, QStringLiteral("a.mp4")}, {2, QStringLiteral("b.mp4")}}, {});
        simulated.removeInput(2);
        QCOMPARE(failed.size(), 1);
        QCOMPARE(failed.first().first().toInt(), 2);
        QCOMPARE(state.size(), 1);
        simulated.loadProject(Project());
        QCOMPARE(state.size(), 2);
        QVERIFY(!state.last().first().toBool());
    }

};

QTEST_MAIN(TestMultiCorderEdges)
#include "tst_multicorderedges.moc"
