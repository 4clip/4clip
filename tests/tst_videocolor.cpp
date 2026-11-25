#include "ExternalOutputController.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MemorySecretStore.h"
#include "OnAirWatch.h"
#include "OutputController.h"
#include "ProjectSerializer.h"
#include "RecordingController.h"
#include "ScreenList.h"
#include "StreamingController.h"
#include "VideoColor.h"
#include "VideoFormats.h"
#include "VideoSettingsController.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

class OneScreen final : public ScreenList
{
public:
    QList<ScreenInfo> screens() const override
    {
        return {{QStringLiteral("Built-in"), QStringLiteral("Tela do MacBook"), 3024, 1964, 120, true}};
    }
};

Input camera(InputId id)
{
    Input input;
    input.id = id;
    input.name = QStringLiteral("Câmera %1").arg(id);
    return input;
}

// O preset gravado e aberto de novo, com o objeto "format" trocado pelo que `edit` fizer.
template<typename Edit>
Project reopened(const Project &project, Edit edit)
{
    QJsonObject root = QJsonDocument::fromJson(ProjectSerializer::toJson(project)).object();
    QJsonObject format = root.value(QStringLiteral("format")).toObject();
    edit(format);
    root.insert(QStringLiteral("format"), format);
    Project loaded;
    QString error;
    if (!ProjectSerializer::fromJson(QJsonDocument(root).toJson(), &loaded, &error, nullptr))
        qWarning() << "preset não abriu:" << error;
    return loaded;
}

VideoFormat rec601Full()
{
    return {1920, 1080, 30.0, {VideoColor::Space::Rec601, VideoColor::Range::Full}};
}

} // namespace

// Configurações › Vídeo e saída: espaço e faixa de cor do program. Vão no formato do preset e
// seguem o mesmo caminho dele até o motor (setVideoFormat), com a mesma trava de saída no ar.
class TestVideoColor : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    QTemporaryDir recordingDir;
    OutputController *output = nullptr;
    OneScreen screens;
    InputModel *inputs = nullptr;
    ExternalOutputController *externals = nullptr;
    OnAirWatch *onAir = nullptr;
    VideoSettingsController *video = nullptr;

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        recording->update({{QStringLiteral("folder"), recordingDir.path()}});
        output = new OutputController(engine, streaming, recording, this);
        inputs = new InputModel(this);
        inputs->setInputs({camera(1), camera(2)});
        externals = new ExternalOutputController(engine, &screens, inputs, QStringLiteral("ESTUDIO"), this);
        onAir = new OnAirWatch(output, externals, this);
        video = new VideoSettingsController({engine, inputs, onAir}, this);
    }

    void cleanup()
    {
        delete video;
        delete onAir;
        delete externals;
        delete inputs;
        delete output;
        delete recording;
        delete streaming;
        delete engine;
    }

    // --- Domínio ---

    void defaultIsRec709Limited()
    {
        const VideoFormat format;
        QCOMPARE(format.color.space, VideoColor::Space::Rec709);
        QCOMPARE(format.color.range, VideoColor::Range::Limited);
    }

    void colorRoundTripsInMap()
    {
        const VideoColor color{VideoColor::Space::Rec601, VideoColor::Range::Full};
        const QVariantMap map = color.toMap();
        QCOMPARE(map.value(QStringLiteral("colorSpace")).toString(), QStringLiteral("rec601"));
        QCOMPARE(map.value(QStringLiteral("colorRange")).toString(), QStringLiteral("full"));
        QCOMPARE(VideoColor::fromMap(map), color);
    }

    void unknownColorNamesFallBackToDefaults()
    {
        const VideoColor color = VideoColor::fromMap({{QStringLiteral("colorSpace"), QStringLiteral("rec2100pq")},
                                                      {QStringLiteral("colorRange"), true}});
        QCOMPARE(color, VideoColor{});
        QCOMPARE(VideoColor::fromMap({}), VideoColor{});
    }

    void sameFrameIgnoresColor()
    {
        const VideoFormat standard;
        QVERIFY(!VideoFormats::same(standard, rec601Full()));
        QVERIFY(VideoFormats::sameFrame(standard, rec601Full()));
        QVERIFY(!VideoFormats::sameFrame(standard, {1280, 720, 30.0}));
        QVERIFY(VideoFormats::same(rec601Full(), rec601Full()));
    }

    // --- Preset ---

    void colorRoundTripsInPreset()
    {
        Project project;
        project.format = rec601Full();
        QJsonObject saved;
        const Project loaded = reopened(project, [&](QJsonObject &format) { saved = format; });
        QCOMPARE(saved.value(QStringLiteral("colorSpace")).toString(), QStringLiteral("rec601"));
        QCOMPARE(saved.value(QStringLiteral("colorRange")).toString(), QStringLiteral("full"));
        QCOMPARE(loaded.format.color, rec601Full().color);
        QCOMPARE(loaded.format.height, 1080);
    }

    void oldPresetWithoutColorUsesRec709Limited()
    {
        Project project;
        project.format = rec601Full();
        const Project loaded = reopened(project, [](QJsonObject &format) {
            format.remove(QStringLiteral("colorSpace"));
            format.remove(QStringLiteral("colorRange"));
        });
        QCOMPARE(loaded.format.color, VideoColor{});
    }

    // --- Controlador ---

    void colorSpaceGoesToEngine()
    {
        QSignalSpy changed(video, &VideoSettingsController::changed);
        video->setColorSpace(QStringLiteral("rec601"));
        QCOMPARE(engine->videoFormatCalls.size(), 1);
        const auto &[requested, sources] = engine->videoFormatCalls.first();
        QCOMPARE(requested.color.space, VideoColor::Space::Rec601);
        QCOMPARE(requested.color.range, VideoColor::Range::Limited);
        QVERIFY(VideoFormats::sameFrame(requested, VideoFormat{})); // o quadro não muda
        QCOMPARE(sources.size(), 2);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(video->formatMap().value(QStringLiteral("colorSpace")).toString(), QStringLiteral("rec601"));
    }

    void colorRangeGoesToEngine()
    {
        video->setColorRange(QStringLiteral("full"));
        QCOMPARE(engine->videoFormatCalls.size(), 1);
        QCOMPARE(engine->videoFormatCalls.first().first.color.range, VideoColor::Range::Full);
        QCOMPARE(video->format().color.range, VideoColor::Range::Full);
        QCOMPARE(video->formatMap().value(QStringLiteral("colorRange")).toString(), QStringLiteral("full"));
    }

    void unknownOrSameColorIgnored()
    {
        video->setColorSpace(QStringLiteral("rec2100pq")); // HDR fica de fora (NV12 é 8 bits)
        video->setColorSpace(QString());
        video->setColorSpace(QStringLiteral("rec709")); // igual ao atual
        video->setColorRange(QStringLiteral("partial"));
        video->setColorRange(QStringLiteral("limited")); // igual ao atual
        QVERIFY(engine->videoFormatCalls.isEmpty());
    }

    void colorRefusedByEngineKeepsPrevious()
    {
        engine->refuseVideoFormat = true;
        QSignalSpy changed(video, &VideoSettingsController::changed);
        video->setColorRange(QStringLiteral("full"));
        QCOMPARE(engine->videoFormatCalls.size(), 1);
        QCOMPARE(changed.count(), 0);
        QCOMPARE(video->format().color.range, VideoColor::Range::Limited);
    }

    void colorLockedWhileRecording()
    {
        output->toggleRecording();
        QVERIFY(video->locked());
        video->setColorSpace(QStringLiteral("rec601"));
        video->setColorRange(QStringLiteral("full"));
        QVERIFY(engine->videoFormatCalls.isEmpty());
        QCOMPARE(video->format().color, VideoColor{});

        output->toggleRecording();
        video->setColorRange(QStringLiteral("full"));
        QCOMPARE(engine->videoFormatCalls.size(), 1);
    }

    void resolutionKeepsChosenColor()
    {
        video->setColorSpace(QStringLiteral("rec601"));
        video->setResolution(1280, 720);
        QCOMPARE(engine->videoFormatCalls.size(), 2);
        const VideoFormat requested = engine->videoFormatCalls.last().first;
        QCOMPARE(requested.height, 720);
        QCOMPARE(requested.color.space, VideoColor::Space::Rec601);
    }

    void engineConfirmingOnlyColorNotifies()
    {
        QSignalSpy changed(video, &VideoSettingsController::changed);
        emit engine->videoFormatChanged(rec601Full());
        QCOMPARE(changed.count(), 1);
        QCOMPARE(video->format().color, rec601Full().color);
        emit engine->videoFormatChanged(rec601Full()); // mesmo valor: sem NOTIFY
        QCOMPARE(changed.count(), 1);
    }
};

QTEST_GUILESS_MAIN(TestVideoColor)
#include "tst_videocolor.moc"
